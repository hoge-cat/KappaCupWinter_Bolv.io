#pragma once
#include <Xinput.h>

namespace ControllerInput
{
	struct Stick
	{
		float x = 0;
		float y = 0;
		bool Active() const { return x != 0 || y != 0; }
	};

	void Update();
	bool IsCurrent();
	void UseMouseAndKeyboard();
	bool Held(WORD button);
	bool Pressed(WORD button);
	bool MenuUp();
	bool MenuDown();
	bool MenuLeft();
	bool MenuRight();
	bool FireHeld(bool autoSpin = false);
	bool SecondaryHeld();
	Stick Move();
	Stick Aim();
	void VibrateOnHit();
	void StopVibration();
}
