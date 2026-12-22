#include "stdafx.h"
#include "ControllerInput.h"
#include "GameSettings.h"
#include "system/system.h"
#include <cmath>

namespace ControllerInput
{
	namespace
	{
		constexpr DWORD NO_CONTROLLER = XUSER_MAX_COUNT;
		DWORD controller = NO_CONTROLLER;
		XINPUT_GAMEPAD state{};
		WORD pressed = 0;
		Stick move, aim;
		bool current = false;
		bool wasActive = false;
		bool waitForNeutral = true;
		ULONGLONG vibrationEnd = 0;
		ULONGLONG nextConnectionCheck = 0;

		Stick ReadStick(SHORT rawX, SHORT rawY, int deadZonePercent)
		{
			const float x = rawX / 32768.0f;
			const float y = rawY / 32768.0f;
			const float length = std::sqrt(x * x + y * y);
			const float deadZone = deadZonePercent / 100.0f;
			if (length <= deadZone)
				return {};
			const float magnitude = (std::fmin(length, 1.0f) - deadZone) / (1.0f - deadZone);
			return {x * magnitude / length, y * magnitude / length};
		}

		bool KeyboardOrMouseButtonHeld()
		{
			const int keys[] = {'W', 'A', 'S', 'D', 'R', 'T', 'E', 'C', VK_LBUTTON, VK_RBUTTON, VK_RETURN, VK_SPACE,
			                    VK_ESCAPE, VK_SHIFT, VK_TAB, VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT};
			for (int key : keys)
				if ((GetAsyncKeyState(key) & 0x8000) != 0)
					return true;
			return false;
		}
	}

	void StopVibration()
	{
		if (vibrationEnd && controller != NO_CONTROLLER)
		{
			XINPUT_VIBRATION off{};
			XInputSetState(controller, &off);
		}
		vibrationEnd = 0;
	}

	void Update()
	{
		const bool active = GetForegroundWindow() == g_hWnd;
		XINPUT_STATE next{};
		const ULONGLONG now = GetTickCount64();
		const bool disconnected = controller != NO_CONTROLLER && XInputGetState(controller, &next) != ERROR_SUCCESS;
		if (disconnected || (controller == NO_CONTROLLER && now >= nextConnectionCheck))
		{
			StopVibration();
			controller = NO_CONTROLLER;
			nextConnectionCheck = now + 500;
			for (DWORD index = 0; index < XUSER_MAX_COUNT; ++index)
			{
				if (XInputGetState(index, &next) == ERROR_SUCCESS)
				{
					controller = index;
					break;
				}
			}
			waitForNeutral = true;
		}

		if (!active || !GameSettings::GetControllerVibration() || now >= vibrationEnd)
			StopVibration();
		if (!active || !wasActive)
			waitForNeutral = true;
		wasActive = active;

		const WORD previous = state.wButtons;
		pressed = 0;
		state = {};
		move = {};
		aim = {};
		if (controller == NO_CONTROLLER)
		{
			current = false;
			return;
		}
		if (!active)
			return;

		const auto& pad = next.Gamepad;
		const Stick nextMove = ReadStick(pad.sThumbLX, pad.sThumbLY, GameSettings::GetStickDeadZone(false));
		const Stick nextAim = ReadStick(pad.sThumbRX, pad.sThumbRY, GameSettings::GetStickDeadZone(true));
		const bool padActive = pad.wButtons || nextMove.Active() || nextAim.Active() ||
		                       pad.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD ||
		                       pad.bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD;
		if (waitForNeutral)
		{
			waitForNeutral = padActive;
			return;
		}
		if (KeyboardOrMouseButtonHeld())
			current = false;
		else if (padActive)
			current = true;
		state = pad;
		move = nextMove;
		aim = nextAim;
		pressed = state.wButtons & ~previous;
	}

	bool IsCurrent() { return current && wasActive; }
	void UseMouseAndKeyboard() { current = false; }
	bool Held(WORD button) { return (state.wButtons & button) != 0; }
	bool Pressed(WORD button) { return (pressed & button) != 0; }
	bool MenuUp() { return Held(XINPUT_GAMEPAD_DPAD_UP) || move.y > 0.5f; }
	bool MenuDown() { return Held(XINPUT_GAMEPAD_DPAD_DOWN) || move.y < -0.5f; }
	bool MenuLeft() { return Held(XINPUT_GAMEPAD_DPAD_LEFT) || move.x < -0.5f; }
	bool MenuRight() { return Held(XINPUT_GAMEPAD_DPAD_RIGHT) || move.x > 0.5f; }
	bool SecondaryHeld()
	{
		if (GetForegroundWindow() != g_hWnd)
			return false;
		if (IsCurrent())
			return Held(XINPUT_GAMEPAD_RIGHT_SHOULDER);
		return (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0 && (GetAsyncKeyState(VK_RBUTTON) & 0x8000) == 0;
	}
	bool FireHeld(bool autoSpin)
	{
		return IsCurrent() && (state.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD ||
		                       (GameSettings::GetAutoFire() && (aim.Active() || autoSpin)));
	}
	Stick Move() { return move; }
	Stick Aim() { return aim; }

	void VibrateOnHit()
	{
		if (!IsCurrent() || !GameSettings::GetControllerVibration() || controller == NO_CONTROLLER)
			return;
		XINPUT_VIBRATION hit{14000, 21000};
		if (XInputSetState(controller, &hit) == ERROR_SUCCESS)
			vibrationEnd = GetTickCount64() + 110;
	}
}
