#include "stdafx.h"
#include "ControllerInput.h"
#include "SettingsUI.h"
#include "GameSettings.h"
#include "AudioManager.h"
#include "InGameUI.h"
#include "system/system.h"
#include <cmath>
#include <cwchar>

namespace
{
	constexpr float ROW_Y[] = {330, 249, 168, 87, 6, -75, -156, -254};
	constexpr int SLIDER_ROWS[] = {0, 1, 2, 4, 5};
	constexpr int VIBRATION_ROW = 6;
	constexpr float NOTICE_Y = -315.0f;
	constexpr float SLIDER_LEFT = -50, SLIDER_WIDTH = 400;
	constexpr float OPTION_VALUE_X = 235.0f;

	struct SliderRange
	{
		int minimum, maximum;
	};

	SliderRange GetSliderRange(int slider)
	{
		return slider < 3 ? SliderRange{0, 100}
		                  : SliderRange{GameSettings::MIN_SENSITIVITY, GameSettings::MAX_SENSITIVITY};
	}

	int GetSliderValue(int slider)
	{
		if (slider < 3)
			return GameSettings::GetVolume(slider);
		return slider == 3 ? GameSettings::GetStickSensitivity() : GameSettings::GetMouseSensitivity();
	}

	void SetSliderValue(int slider, int value)
	{
		if (slider < 3)
			GameSettings::SetVolume(slider, value);
		else if (slider == 3)
			GameSettings::SetStickSensitivity(value);
		else
			GameSettings::SetMouseSensitivity(value);
	}

	int FindSlider(int row)
	{
		for (int i = 0; i < static_cast<int>(_countof(SLIDER_ROWS)); ++i)
			if (SLIDER_ROWS[i] == row)
				return i;
		return -1;
	}

	bool Pressed(int key)
	{
		return (GetAsyncKeyState(key) & 0x8000) != 0;
	}

	bool Repeat(int direction, int& last, float& timer, float deltaTime)
	{
		timer -= deltaTime;
		if (!direction)
		{
			last = 0;
			timer = 0;
			return false;
		}
		if (direction != last)
		{
			last = direction;
			timer = 0.40f;
			return true;
		}
		if (timer > 0)
		{
			return false;
		}
		timer = 0.16f;
		return true;
	}
} // namespace

void SettingsUI::Start(bool showGear)
{
	m_showGear = showGear;
	if (m_showGear)
	{
		m_gear.Init("Assets/sprite/SettingsGear.dds", 76, 76);
		m_gear.SetPosition(Vector3(865, 455, 0));
		m_gear.Update();
		SetGearSelected(false);
	}
	BolvUI::Rect(m_overlay, UI_SPACE_WIDTH, UI_SPACE_HEIGHT, 0, 0, Vector4(0, 0, 0, 0.75f));
	BolvUI::Rect(m_panel, 1080, 950, 0, 0, Vector4(0.04f, 0.07f, 0.10f, 1));
	BolvUI::Center(m_heading, L"設定", 0, 420, 1.1f);
	const wchar_t* labels[] = {L"マスターボリューム", L"SE音量", L"BGM音量", L"画面モード",
	                           L"スティック感度", L"マウス感度", L"振動", L"閉じる"};
	for (int i = 0; i < ROW_COUNT; ++i)
	{
		BolvUI::Rect(m_rows[i], 960, i == CLOSE_ROW ? 62 : 66, 0, ROW_Y[i], Vector4(1, 1, 1, 1));
		BolvUI::Center(m_labels[i], labels[i], i == CLOSE_ROW ? 0 : -235, ROW_Y[i], 0.68f);
	}
	for (int i = 0; i < SLIDER_COUNT; ++i)
	{
		const float y = ROW_Y[SLIDER_ROWS[i]];
		BolvUI::Rect(m_tracks[i], SLIDER_WIDTH, 12, 150, y, Vector4(0.16f, 0.24f, 0.31f, 1));
		BolvUI::Rect(m_fills[i], SLIDER_WIDTH, 12, 150, y, Vector4(0.08f, 0.73f, 0.93f, 1));
		BolvUI::Rect(m_knobs[i], 20, 32, 150, y, Vector4(0.85f, 0.96f, 1, 1));
	}
	BolvUI::Center(m_notice, L"", 0, NOTICE_Y, 0.43f);
	Refresh();
}

bool SettingsUI::HitGear(float x, float y) const
{
	const float dx = x - 865, dy = y - 455;
	return dx * dx + dy * dy <= 42 * 42;
}

void SettingsUI::SetGearSelected(bool selected)
{
	m_gear.SetMulColor(selected ? Vector4(0.02f, 0.40f, 0.58f, 1) : Vector4(0.16f, 0.23f, 0.28f, 1));
}

void SettingsUI::Open()
{
	m_open = true;
	m_selected = 0;
	m_drag = -1;
	m_saveFailureAcknowledged = false;
	m_blocked = true;
	m_lastNavigation = m_lastAdjustment = 0;
	m_navigationTimer = m_adjustmentTimer = 0;
	m_wasMouse = Pressed(VK_LBUTTON);
	m_wasConfirm = Pressed(VK_RETURN) || Pressed(VK_SPACE) || ControllerInput::Held(XINPUT_GAMEPAD_A);
	m_wasEscape = Pressed(VK_ESCAPE) || ControllerInput::Held(XINPUT_GAMEPAD_B);
	GetCursorPos(&m_lastMouse);
	BolvUI::Center(m_notice, L"", 0, NOTICE_Y, 0.43f);
	Refresh();
}

int SettingsUI::HitRow(float x, float y) const
{
	if (std::fabs(x) > 480)
	{
		return -1;
	}
	for (int i = 0; i < ROW_COUNT; ++i)
	{
		if (std::fabs(y - ROW_Y[i]) <= 38)
		{
			return i;
		}
	}
	return -1;
}

void SettingsUI::Close()
{
	m_drag = -1;
	if (!GameSettings::Save() && !m_saveFailureAcknowledged)
	{
		BolvUI::Center(m_notice, L"保存できませんでした。この起動中は設定が有効です。", 0, NOTICE_Y, 0.43f);
		// 保存に失敗した場合も、次の閉じる操作で設定画面を終了できる。
		m_saveFailureAcknowledged = true;
		return;
	}
	m_open = false;
	AudioManager::PlaySelectSE();
}

void SettingsUI::Refresh()
{
	for (int i = 0; i < ROW_COUNT; ++i)
	{
		m_rows[i].SetMulColor(i == m_selected ? Vector4(0.06f, 0.22f, 0.30f, 1) : Vector4(0.05f, 0.09f, 0.13f, 1));
	}
	for (int i = 0; i < SLIDER_COUNT; ++i)
	{
		const int percent = GetSliderValue(i);
		const auto range = GetSliderRange(i);
		const float fraction = static_cast<float>(percent - range.minimum) / (range.maximum - range.minimum);
		const float y = ROW_Y[SLIDER_ROWS[i]];
		m_fills[i].SetScale(Vector3(fraction, 1, 1));
		m_fills[i].SetPosition(Vector3(SLIDER_LEFT + SLIDER_WIDTH * fraction * 0.5f, y, 0));
		m_fills[i].Update();
		m_knobs[i].SetPosition(Vector3(SLIDER_LEFT + SLIDER_WIDTH * fraction, y, 0));
		m_knobs[i].Update();
		wchar_t value[16];
		swprintf_s(value, L"%d％", percent);
		BolvUI::Center(m_values[i], value, 430, y, 0.65f);
	}
	BolvUI::Center(m_mode, GameSettings::GetFullscreen() ? L"フルスクリーン" : L"ウィンドウ", OPTION_VALUE_X, ROW_Y[3], 0.62f);
	BolvUI::Center(m_vibration, GameSettings::GetControllerVibration() ? L"オン" : L"オフ", OPTION_VALUE_X, ROW_Y[VIBRATION_ROW], 0.62f);
}

void SettingsUI::Update()
{
	if (!m_open)
	{
		return;
	}
	const bool active = GetForegroundWindow() == g_hWnd;
	const bool mouse = Pressed(VK_LBUTTON);
	const bool confirm = Pressed(VK_RETURN) || Pressed(VK_SPACE) || ControllerInput::Held(XINPUT_GAMEPAD_A);
	const bool escape = Pressed(VK_ESCAPE) || ControllerInput::Held(XINPUT_GAMEPAD_B);
	const bool up = ControllerInput::MenuUp() || Pressed(VK_UP) || Pressed('W');
	const bool down = ControllerInput::MenuDown() || Pressed(VK_DOWN) || Pressed('S') || Pressed(VK_TAB);
	const bool left = ControllerInput::MenuLeft() || Pressed(VK_LEFT) || Pressed('A');
	const bool right = ControllerInput::MenuRight() || Pressed(VK_RIGHT) || Pressed('D');
	const float deltaTime = g_gameTime->GetFrameDeltaTime();
	if (!active)
	{
		m_blocked = true;
		m_drag = -1;
	}
	int hovered = -1;
	float x = 0, y = 0;
	POINT point = {};
	bool validMouse = false;
	if (active && GetCursorPos(&point))
	{
		const bool moved = point.x != m_lastMouse.x || point.y != m_lastMouse.y;
		m_lastMouse = point;
		RECT client;
		if (ScreenToClient(g_hWnd, &point) && GetClientRect(g_hWnd, &client) && client.right > 0 && client.bottom > 0)
		{
			x = point.x * static_cast<float>(UI_SPACE_WIDTH) / client.right - UI_SPACE_WIDTH * 0.5f;
			y = UI_SPACE_HEIGHT * 0.5f - point.y * static_cast<float>(UI_SPACE_HEIGHT) / client.bottom;
			validMouse = point.x >= 0 && point.y >= 0 && point.x < client.right && point.y < client.bottom;
			hovered = validMouse ? HitRow(x, y) : -1;
			if (moved && hovered >= 0 && m_drag < 0)
			{
				m_selected = hovered;
			}
		}
	}
	const bool clicked = active && mouse && !m_wasMouse;
	const bool accepted = active && confirm && !m_wasConfirm;
	if (active && ((escape && !m_wasEscape) || (accepted && m_selected == CLOSE_ROW) || (clicked && hovered == CLOSE_ROW)))
	{
		Close();
	}
	else if (active)
	{
		if (clicked && hovered >= 0)
		{
			m_selected = hovered;
			if (x >= SLIDER_LEFT - 12 && x <= SLIDER_LEFT + SLIDER_WIDTH + 12)
			{
				m_drag = FindSlider(hovered);
			}
		}
		if (m_drag >= 0 && mouse && validMouse)
		{
			const auto range = GetSliderRange(m_drag);
			const float fraction = BolvUI::Clamp01((x - SLIDER_LEFT) / SLIDER_WIDTH);
			SetSliderValue(m_drag, range.minimum + static_cast<int>(std::round(fraction * (range.maximum - range.minimum))));
		}
		if (!mouse && m_drag >= 0)
		{
			m_drag = -1;
			AudioManager::PlaySelectSE();
		}
		if (m_blocked)
		{
			if (!up && !down && !left && !right)
			{
				m_blocked = false;
			}
		}
		else if (m_drag < 0)
		{
			if (Repeat(up == down ? 0 : (up ? -1 : 1), m_lastNavigation, m_navigationTimer, deltaTime))
			{
				m_selected = (m_selected + (up ? -1 : 1) + ROW_COUNT) % ROW_COUNT;
			}
			if (Repeat(left == right ? 0 : (left ? -1 : 1), m_lastAdjustment, m_adjustmentTimer, deltaTime))
			{
				const int slider = FindSlider(m_selected);
				if (slider >= 0)
				{
					SetSliderValue(slider, GetSliderValue(slider) + (left ? -5 : 5));
					AudioManager::PlaySelectSE();
				}
			}
		}
		if (m_selected == 3 && ((clicked && hovered == 3) || accepted))
		{
			if (!GameSettings::SetFullscreen(!GameSettings::GetFullscreen()))
			{
				BolvUI::Center(m_notice, L"画面モードを変更できませんでした。", 0, NOTICE_Y, 0.43f);
			}
			else
			{
				AudioManager::PlaySelectSE();
			}
		}
		if (m_selected == VIBRATION_ROW && (accepted || (clicked && hovered == VIBRATION_ROW)))
		{
			GameSettings::SetControllerVibration(!GameSettings::GetControllerVibration());
			AudioManager::PlaySelectSE();
		}
		Refresh();
	}
	m_wasMouse = mouse;
	m_wasConfirm = confirm;
	m_wasEscape = escape;
}

void SettingsUI::Render(RenderContext& rc)
{
	if (m_showGear)
		m_gear.Draw(rc);
	if (!m_open)
	{
		return;
	}
	m_overlay.Draw(rc);
	m_panel.Draw(rc);
	m_heading.Draw(rc);
	for (auto& row : m_rows)
	{
		row.Draw(rc);
	}
	for (int i = 0; i < SLIDER_COUNT; ++i)
	{
		m_tracks[i].Draw(rc);
		m_fills[i].Draw(rc);
		m_knobs[i].Draw(rc);
	}
	for (auto& label : m_labels)
	{
		label.Draw(rc);
	}
	for (auto& value : m_values)
	{
		value.Draw(rc);
	}
	m_mode.Draw(rc);
	m_vibration.Draw(rc);
	m_notice.Draw(rc);
}
