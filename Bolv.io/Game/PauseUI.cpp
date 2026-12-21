#include "stdafx.h"
#include "ControllerInput.h"
#include "AudioManager.h"
#include "PauseUI.h"
#include "InGameUI.h"
#include "system/system.h"
#include <cmath>
#include <cwchar>

namespace
{
	constexpr float BUTTON_Y[] = {120, 20, -80, -180};

	bool Pressed(int key)
	{
		return (GetAsyncKeyState(key) & 0x8000) != 0;
	}
} // namespace

bool PauseUI::Start()
{
	g_isCursorVisible = true;
	ClipCursor(nullptr);
	while (ShowCursor(TRUE) < 0)
	{
	}
	SetCursor(LoadCursor(nullptr, IDC_ARROW));
	BolvUI::Rect(m_background, UI_SPACE_WIDTH, UI_SPACE_HEIGHT, 0, 0, Vector4(0, 0, 0, 0.65f));
	BolvUI::Rect(m_panel, 680, 620, 0, 0, Vector4(0.045f, 0.075f, 0.11f, 1));
	BolvUI::Center(m_heading, L"ポーズ", 0, 235, 1.4f);
	m_heading.SetColor(Vector4(0.30f, 0.85f, 1, 1));
	const wchar_t* labels[] = {L"再開", L"設定", L"リスタート", L"タイトルへ"};
	for (int i = 0; i < BUTTON_COUNT; ++i)
	{
		BolvUI::Rect(m_borders[i], 484, 86, 0, BUTTON_Y[i], Vector4(1, 1, 1, 1));
		BolvUI::Rect(m_fills[i], 480, 82, 0, BUTTON_Y[i], Vector4(1, 1, 1, 1));
		BolvUI::Center(m_labels[i], labels[i], 0, BUTTON_Y[i], 0.95f);
	}
	BolvUI::Center(m_hint, L"Esc：再開　WASD・上下キー：選択\nEnter／Space・左クリック：決定", 0, -265, 0.48f);
	m_hint.SetColor(Vector4(0.50f, 0.64f, 0.73f, 1));
	GetCursorPos(&m_lastMouse);
	m_wasMousePressed = Pressed(VK_LBUTTON);
	m_wasEnterPressed = Pressed(VK_RETURN) || Pressed(VK_SPACE) || ControllerInput::Held(XINPUT_GAMEPAD_A);
	m_navigationBlocked = ControllerInput::MenuUp() || ControllerInput::MenuDown() || Pressed(VK_UP) || Pressed('W') || Pressed('A') || Pressed(VK_DOWN) || Pressed('S') ||
	                      Pressed('D') || Pressed(VK_TAB);
	m_settings.Start(false);
	UpdateColors();
	return true;
}

int PauseUI::HitTest(float x, float y) const
{
	if (std::fabs(x) > 240)
	{
		return -1;
	}
	for (int i = 0; i < BUTTON_COUNT; ++i)
	{
		if (std::fabs(y - BUTTON_Y[i]) <= 41)
		{
			return i;
		}
	}
	return -1;
}

void PauseUI::UpdateColors()
{
	for (int i = 0; i < BUTTON_COUNT; ++i)
	{
		m_borders[i].SetMulColor(i == m_selected ? Vector4(0.08f, 0.73f, 0.93f, 1) : Vector4(0.12f, 0.20f, 0.28f, 1));
		m_fills[i].SetMulColor(i == m_selected ? Vector4(0.04f, 0.20f, 0.29f, 1) : Vector4(0.045f, 0.075f, 0.11f, 1));
	}
}

void PauseUI::Update()
{
	const bool active = GetForegroundWindow() == g_hWnd;
	const bool mousePressed = Pressed(VK_LBUTTON);
	const bool enterPressed = Pressed(VK_RETURN) || Pressed(VK_SPACE) || ControllerInput::Held(XINPUT_GAMEPAD_A);
	if (m_settings.IsOpen())
	{
		m_settings.Update();
		m_settingsJustClosed = !m_settings.IsOpen();
		m_wasMousePressed = mousePressed;
		m_wasEnterPressed = enterPressed;
		m_navigationBlocked = true;
		GetCursorPos(&m_lastMouse);
		return;
	}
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
		if (clicked || confirmed)
		{
			const auto action = static_cast<Action>(m_selected + 1);
			if (action == Action::Settings)
			{
				m_settings.Open();
				AudioManager::PlaySelectSE();
			}
			else
				m_action = action;
		}
	}
	m_wasMousePressed = mousePressed;
	m_wasEnterPressed = enterPressed;
	UpdateColors();
}

PauseUI::Action PauseUI::ConsumeAction()
{
	const Action action = m_action;
	m_action = Action::None;
	return action;
}

bool PauseUI::SettingsOwnsInput()
{
	const bool ownsInput = m_settings.IsOpen() || m_settingsJustClosed;
	m_settingsJustClosed = false;
	return ownsInput;
}

void PauseUI::Render(RenderContext& rc)
{
	m_background.Draw(rc);
	m_panel.Draw(rc);
	m_heading.Draw(rc);
	for (int i = 0; i < BUTTON_COUNT; ++i)
	{
		m_borders[i].Draw(rc);
		m_fills[i].Draw(rc);
		m_labels[i].Draw(rc);
	}
	BolvUI::Center(m_hint, ControllerInput::IsCurrent() ? L"十字キー：選択　A：決定　B／メニューボタン：再開"
	    : L"Esc：再開　WASD・上下キー：選択\nEnter／Space・左クリック：決定", 0, -265, 0.48f);
	m_hint.Draw(rc);
	m_settings.Render(rc);
}

void PauseUI::UpdateNavigation(bool up, bool down, bool active, float deltaTime)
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
		navigate = m_navigationCooldown <= 0.000001f;
	}
	else
	{
		m_navigationRepeat -= deltaTime;
		navigate = m_navigationRepeat <= 0.000001f && m_navigationCooldown <= 0.000001f;
	}
	if (navigate)
	{
		// Share the cooldown across keys and directions; never catch up in a loop.
		m_selected = (m_selected + direction + BUTTON_COUNT) % BUTTON_COUNT;
		m_navigationCooldown = INPUT_INTERVAL;
		if (m_navigationRepeat <= 0.000001f)
		{
			m_navigationRepeat = INPUT_INTERVAL;
		}
	}
}
