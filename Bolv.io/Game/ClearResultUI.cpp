#include "stdafx.h"
#include "ControllerInput.h"
#include "AudioManager.h"
#include "ClearResultUI.h"
#include "InGameUI.h"
#include "system/system.h"
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <string>

namespace
{
	constexpr float BUTTON_X = 473.0f;
	constexpr float BUTTON_Y[] = {-96.0f, -227.0f};
	constexpr float BUTTON_WIDTH = 554.0f;
	constexpr float BUTTON_HEIGHT = 96.0f;
	constexpr float STAT_X = -405.0f;
	constexpr float SCORE_Y = -73.0f;
	constexpr float SHOWCASE_WIDTH = UI_SPACE_WIDTH;
	constexpr float SHOWCASE_PADDING = 90.0f;
	constexpr float SHOWCASE_BOTTOM = 82.0f;
	constexpr float SHOWCASE_TOP = 382.0f;
	constexpr float STAT_WIDTH = 740.0f;
	constexpr float SHOWCASE_DEPTH = 475.0f;
	const Vector4 GOLD(0.85f, 0.56f, 0.13f, 1.0f);

	void OutlineText(FontRender& font, float thickness = 1.5f)
	{
		font.SetColor(Vector4(1, 1, 1, 1));
		font.SetShadowParam(true, thickness, Vector4(0.065f, 0.12f, 0.19f, 1));
	}

	std::wstring FormatScore(int score)
	{
		std::wstring text = std::to_wstring(score);
		const int firstDigit = score < 0 ? 1 : 0;
		for (int index = static_cast<int>(text.size()) - 3; index > firstDigit; index -= 3)
			text.insert(index, 1, L',');
		return text;
	}

	bool Pressed(int key)
	{
		return (GetAsyncKeyState(key) & 0x8000) != 0;
	}
} // namespace

void ClearResultUI::SetResult(int score, int level, float playSeconds,
                              const std::vector<PlayerEvolution::TankClass>& history)
{
	m_score = score;
	m_level = level;
	m_playSeconds = static_cast<int>(std::fmax(0.0f, playSeconds));
	constexpr int bonusPerSecond = 100;
	constexpr int bonusWindowSeconds = 600;
	m_timeBonus = bonusPerSecond * (bonusWindowSeconds - (std::min)(m_playSeconds, bonusWindowSeconds));
	m_history = history;
}

bool ClearResultUI::Start()
{
	g_isCursorVisible = true;
	ClipCursor(nullptr);
	while (ShowCursor(TRUE) < 0)
	{
	}
	SetCursor(LoadCursor(nullptr, IDC_ARROW));
	const float halfHeight = UI_SPACE_HEIGHT * 0.5f;
	m_sky.Init();
	g_camera3D->SetPosition(0.0f, 180.0f, -430.0f);
	g_camera3D->SetTarget(0.0f, 0.0f, 0.0f);
	g_camera3D->SetNear(1.0f);
	g_camera3D->SetFar(10000.0f);
	g_camera3D->Update();

	if (m_history.empty())
		m_history.push_back(PlayerEvolution::Basic);
	m_showcaseNames.resize(m_history.size());
	m_showcaseArrows.resize(m_history.size() - 1);
	const float slotWidth = (SHOWCASE_WIDTH - 2.0f * SHOWCASE_PADDING) / static_cast<float>(m_history.size());
	for (size_t i = 0; i < m_history.size(); ++i)
	{
		auto tank = std::make_unique<TankVisual>();
		tank->Init();
		tank->SetTankClass(m_history[i]);
		tank->SetLevelScale(1.04f * std::fmin(1.0f, slotWidth / 305.0f));
		m_showcaseTanks.push_back(std::move(tank));
		const float x = -SHOWCASE_WIDTH * 0.5f + SHOWCASE_PADDING + (i + 0.5f) * slotWidth;
		BolvUI::Center(m_showcaseNames[i], i == 0 ? L"初期戦車" : BolvUI::TankName(m_history[i]), x, 117, 0.64f);
		OutlineText(m_showcaseNames[i]);
		if (i < m_showcaseArrows.size())
		{
			const Vector4 arrowColor(0.95f, 0.98f, 1, 1);
			for (int stroke = 0; stroke < 2; ++stroke)
			{
				const float sign = stroke == 0 ? 1.0f : -1.0f;
				auto& bar = m_showcaseArrows[i][stroke];
				BolvUI::Rect(bar, 18, 3, x + slotWidth * 0.5f, 235 + sign * 6.0f, arrowColor);
				Quaternion rotation = Quaternion::Identity;
				rotation.SetRotationDeg(Vector3::AxisZ, -sign * 43.0f);
				bar.SetRotation(rotation);
				bar.Update();
			}
		}
	}
	UpdateShowcase();
	BolvUI::Rect(m_panel, SHOWCASE_WIDTH, SHOWCASE_BOTTOM + halfHeight, 0,
	             (SHOWCASE_BOTTOM - halfHeight) * 0.5f, Vector4(0.91f, 0.95f, 0.98f, 1));
	BolvUI::Rect(m_header, SHOWCASE_WIDTH, halfHeight - SHOWCASE_TOP, 0,
	             (SHOWCASE_TOP + halfHeight) * 0.5f, Vector4(0.71f, 0.84f, 0.92f, 1));
	BolvUI::Rect(m_accent, SHOWCASE_WIDTH, 4, 0, SHOWCASE_TOP, GOLD);
	BolvUI::Rect(m_divider, 2, 414, 50, -164, Vector4(0.68f, 0.78f, 0.85f, 1));
	BolvUI::Center(m_heading, L"Result", 0, 456, 2.2f);
	OutlineText(m_heading, 3.0f);

	BolvUI::Rect(m_statPanels[0], STAT_WIDTH, 168, STAT_X, -48, Vector4(0.96f, 0.88f, 0.70f, 1));
	BolvUI::Rect(m_statPanels[1], STAT_WIDTH, 224, STAT_X, -268, Vector4(0.75f, 0.85f, 0.92f, 1));
	BolvUI::Rect(m_statAccents[0], 5, 168, STAT_X - STAT_WIDTH * 0.5f, -48, GOLD);
	BolvUI::Rect(m_statAccents[1], 5, 224, STAT_X - STAT_WIDTH * 0.5f, -268, Vector4(0.30f, 0.64f, 0.87f, 1));

	BolvUI::Center(m_statLabels[0], L"最終スコア", STAT_X, -4, 0.72f);
	BolvUI::Center(m_statLabels[1], L"到達レベル", STAT_X - 147, -345, 0.68f);
	for (auto& label : m_statLabels)
		OutlineText(label);
	BolvUI::Center(m_statValues[0], L"0", STAT_X, SCORE_Y, 2.0f);
	OutlineText(m_statValues[0], 2.5f);
	const std::wstring level = std::to_wstring(m_level);
	BolvUI::Center(m_statValues[1], level.c_str(), STAT_X + 150, -345, 0.68f);
	OutlineText(m_statValues[1]);
	wchar_t time[48];
	swprintf_s(time, L"クリアタイム　%d:%02d", m_playSeconds / 60, m_playSeconds % 60);
	const std::wstring battleScore = L"戦闘スコア　" + FormatScore(m_score);
	const std::wstring timeBonus = L"タイムボーナス　+" + FormatScore(m_timeBonus);
	BolvUI::Center(m_battleScore, battleScore.c_str(), STAT_X, -190, 0.70f);
	BolvUI::Center(m_time, time, STAT_X, -241, 0.70f);
	BolvUI::Center(m_bonus, timeBonus.c_str(), STAT_X, -292, 0.70f);
	for (auto* font : {&m_battleScore, &m_time, &m_bonus})
		OutlineText(*font);
	const wchar_t* labels[] = {L"もう一度", L"タイトルへ"};
	for (int i = 0; i < 2; ++i)
	{
		BolvUI::Rect(m_borders[i], BUTTON_WIDTH + 4, BUTTON_HEIGHT + 4, BUTTON_X, BUTTON_Y[i], Vector4(1, 1, 1, 1));
		BolvUI::Rect(m_fills[i], BUTTON_WIDTH, BUTTON_HEIGHT, BUTTON_X, BUTTON_Y[i], Vector4(1, 1, 1, 1));
		BolvUI::Center(m_labels[i], labels[i], BUTTON_X, BUTTON_Y[i], 0.95f);
		OutlineText(m_labels[i], 2.0f);
	}
	GetCursorPos(&m_lastMouse);
	m_wasMousePressed = Pressed(VK_LBUTTON);
	m_wasEnterPressed = Pressed(VK_RETURN) || Pressed(VK_SPACE) || ControllerInput::Held(XINPUT_GAMEPAD_A);
	m_wasRPressed = Pressed('R');
	m_wasTPressed = Pressed('T') || ControllerInput::Held(XINPUT_GAMEPAD_B);
	m_navigationBlocked = ControllerInput::MenuUp() || ControllerInput::MenuDown() ||
	                      Pressed(VK_UP) || Pressed('W') || Pressed('A') ||
	                      Pressed(VK_DOWN) || Pressed('S') || Pressed('D') || Pressed(VK_TAB);
	UpdateColors();
	AudioManager::PlayClearResultSE();
	return true;
}

int ClearResultUI::HitTest(float x, float y) const
{
	if (std::fabs(x - BUTTON_X) > BUTTON_WIDTH * 0.5f)
	{
		return -1;
	}
	for (int i = 0; i < 2; ++i)
	{
		if (std::fabs(y - BUTTON_Y[i]) <= BUTTON_HEIGHT * 0.5f)
		{
			return i;
		}
	}
	return -1;
}

void ClearResultUI::UpdateColors()
{
	for (int i = 0; i < 2; ++i)
	{
		m_borders[i].SetMulColor(i == m_selected ? GOLD : Vector4(0.68f, 0.77f, 0.84f, 1));
		m_fills[i].SetMulColor(i == m_selected ? Vector4(1.00f, 0.86f, 0.51f, 1) : Vector4(0.91f, 0.95f, 0.98f, 1));
	}
}

void ClearResultUI::Update()
{
	m_revealTime += g_gameTime->GetFrameDeltaTime();
	const float progress = BolvUI::Clamp01(m_revealTime / 0.80f);
	const float rest = 1.0f - progress;
	const int total = m_score + m_timeBonus;
	const int score = progress >= 1.0f ? total : static_cast<int>(total * (1.0 - rest * rest * rest));
	UpdateShowcase();
	if (score != m_displayedScore)
	{
		m_displayedScore = score;
		const std::wstring value = FormatScore(score);
		BolvUI::Center(m_statValues[0], value.c_str(), STAT_X, SCORE_Y, 2.0f);
		OutlineText(m_statValues[0], 2.5f);
	}

	const bool active = GetForegroundWindow() == g_hWnd;
	const bool mousePressed = Pressed(VK_LBUTTON);
	const bool enterPressed = Pressed(VK_RETURN) || Pressed(VK_SPACE) || ControllerInput::Held(XINPUT_GAMEPAD_A);
	const bool rPressed = Pressed('R'), tPressed = Pressed('T') || ControllerInput::Held(XINPUT_GAMEPAD_B);
	POINT mouse;
	int hovered = -1;
	if (active && GetCursorPos(&mouse))
	{
		const bool moved = mouse.x != m_lastMouse.x || mouse.y != m_lastMouse.y;
		m_lastMouse = mouse;
		RECT client;
		if (ScreenToClient(g_hWnd, &mouse) && GetClientRect(g_hWnd, &client) && client.right > client.left &&
		    client.bottom > client.top)
		{
			const float x =
			    mouse.x * static_cast<float>(UI_SPACE_WIDTH) / (client.right - client.left) - UI_SPACE_WIDTH * 0.5f;
			const float y =
			    UI_SPACE_HEIGHT * 0.5f - mouse.y * static_cast<float>(UI_SPACE_HEIGHT) / (client.bottom - client.top);
			hovered = HitTest(x, y);
			if (moved && hovered != -1)
			{
				m_selected = hovered;
			}
		}
	}
	UpdateNavigation(ControllerInput::MenuUp() || Pressed(VK_UP) || Pressed('W') || Pressed('A'),
	                 ControllerInput::MenuDown() || Pressed(VK_DOWN) || Pressed('S') || Pressed('D') || Pressed(VK_TAB), active,
	                 g_gameTime->GetFrameDeltaTime());
	const bool clicked = active && mousePressed && !m_wasMousePressed && hovered != -1;
	const bool confirmed = active && enterPressed && !m_wasEnterPressed;
	if (clicked)
	{
		m_selected = hovered;
	}
	if (m_action == Action::None && active)
	{
		if (tPressed && !m_wasTPressed)
		{
			m_action = Action::Title;
		}
		else if (rPressed && !m_wasRPressed)
		{
			m_action = Action::Retry;
		}
		else if (clicked || confirmed)
		{
			m_action = m_selected == 0 ? Action::Retry : Action::Title;
		}
	}
	m_wasMousePressed = mousePressed;
	m_wasEnterPressed = enterPressed;
	m_wasRPressed = rPressed;
	m_wasTPressed = tPressed;
	UpdateColors();
}

ClearResultUI::Action ClearResultUI::ConsumeAction()
{
	const Action action = m_action;
	m_action = Action::None;
	return action;
}

void ClearResultUI::UpdateShowcase()
{
	const auto& projection = g_camera3D->GetProjectionMatrix();
	const Vector3 right = g_camera3D->GetRight();
	Vector3 up;
	up.Cross(g_camera3D->GetForward(), right);
	const Vector3 center = g_camera3D->GetPosition() + g_camera3D->GetForward() * SHOWCASE_DEPTH;
	const float slotWidth = (SHOWCASE_WIDTH - 2.0f * SHOWCASE_PADDING) / static_cast<float>(m_showcaseTanks.size());
	for (size_t i = 0; i < m_showcaseTanks.size(); ++i)
	{
		const float x = -SHOWCASE_WIDTH * 0.5f + SHOWCASE_PADDING + (i + 0.5f) * slotWidth;
		const Vector3 position = center + right * (x * SHOWCASE_DEPTH / (UI_SPACE_WIDTH * 0.5f * projection.m[0][0])) +
		    up * (245.0f * SHOWCASE_DEPTH / (UI_SPACE_HEIGHT * 0.5f * projection.m[1][1]));
		const Vector3 toCamera = g_camera3D->GetPosition() - position;
		const float viewAngle = std::atan2(toCamera.x, toCamera.z);
		const float angle = viewAngle + 1.25f + 0.65f * std::sin(m_revealTime * 0.9f);
		const Vector3 direction(std::sin(angle), 0, std::cos(angle));
		auto& tank = *m_showcaseTanks[i];
		const Vector3 ground = position - Vector3::AxisY * 27.0f;
		tank.Update(ground, direction);
		if (m_history[i] == PlayerEvolution::AutoGunner)
			tank.UpdateAutoTurret(ground, direction);
		else if (m_history[i] == PlayerEvolution::AutoTrapper || m_history[i] == PlayerEvolution::AutoSmasher)
			tank.UpdateAutoTurret(ground, direction * -1.0f);
		else if (PlayerEvolution::GetPeripheralTurretCount(m_history[i]) > 0)
			tank.UpdatePeripheralTurrets(ground, direction);
	}
}

void ClearResultUI::Render(RenderContext& rc)
{
	m_sky.Draw(rc);
	for (auto& tank : m_showcaseTanks)
		tank->Render(rc, 1.0f);
	for (auto& name : m_showcaseNames)
		name.Draw(rc);
	for (auto& arrow : m_showcaseArrows)
		for (auto& stroke : arrow)
			stroke.Draw(rc);
	m_panel.Draw(rc);
	m_header.Draw(rc);
	m_accent.Draw(rc);
	m_divider.Draw(rc);
	m_heading.Draw(rc);
	for (int i = 0; i < 2; ++i)
	{
		m_statPanels[i].Draw(rc);
		m_statAccents[i].Draw(rc);
		m_statLabels[i].Draw(rc);
		m_statValues[i].Draw(rc);
	}
	m_battleScore.Draw(rc);
	m_time.Draw(rc);
	m_bonus.Draw(rc);
	for (int i = 0; i < 2; ++i)
	{
		m_borders[i].Draw(rc);
		m_fills[i].Draw(rc);
		m_labels[i].Draw(rc);
	}
	BolvUI::Center(m_hint, ControllerInput::IsCurrent() ? L"十字キー：選択　A：決定　B：タイトルへ"
	    : L"上下キー：選択　Enter／Space：決定\nR：もう一度　T：タイトルへ", 0, -454, 0.62f);
	OutlineText(m_hint);
	m_hint.Draw(rc);
}

void ClearResultUI::UpdateNavigation(bool up, bool down, bool active, float deltaTime)
{
	constexpr float INPUT_INTERVAL = 0.20f;
	constexpr float FIRST_REPEAT_DELAY = 0.40f;
	m_navigationCooldown -= deltaTime;
	if (m_navigationCooldown < 0.0f)
	{
		m_navigationCooldown = 0.0f;
	}
	if (!active)
	{
		m_navigationBlocked = true;
	}
	if (m_navigationBlocked)
	{
		if (active && !up && !down)
		{
			m_navigationBlocked = false;
		}
		m_navigationDirection = 0;
		return;
	}
	const int direction = up == down ? 0 : (up ? -1 : 1);
	if (direction == 0)
	{
		m_navigationDirection = 0;
		return;
	}
	bool navigate = false;
	if (direction != m_navigationDirection)
	{
		m_navigationDirection = direction;
		m_navigationRepeat = FIRST_REPEAT_DELAY;
		navigate = true;
	}
	else
	{
		m_navigationRepeat -= deltaTime;
		navigate = m_navigationRepeat <= 0.000001f && m_navigationCooldown <= 0.000001f;
	}
	if (navigate)
	{
		// Share the cooldown across keys and directions; never catch up in a loop.
		m_selected = 1 - m_selected;
		m_navigationCooldown = INPUT_INTERVAL;
		if (m_navigationRepeat <= 0.000001f)
		{
			m_navigationRepeat = INPUT_INTERVAL;
		}
	}
}
