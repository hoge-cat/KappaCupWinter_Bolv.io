#pragma once

namespace GunnerSettings
{
	struct Barrel
	{
		float offset;
		float width;
		float length;
	};

	// 中央2本は長め、外側2本は短く細い。左右を交互に使う順序。
	constexpr Barrel BARRELS[] = {
	    {-6.0f, 0.58f, 1.02f}, {6.0f, 0.58f, 1.02f}, {-14.5f, 0.29f, 0.85f}, {14.5f, 0.29f, 0.85f}
	};
	constexpr Barrel TRAPPER_BARRELS[] = {{-6.0f, 0.54f, 1.0f}, {6.0f, 0.54f, 1.0f}};
	constexpr int TRAPPER_BARREL_COUNT = sizeof(TRAPPER_BARRELS) / sizeof(TRAPPER_BARRELS[0]);
	constexpr float TRAPPER_BULLET_SIZE = 0.45f;
	constexpr float REAR_LAUNCHER_WIDTH = 1.45f;
	constexpr float REAR_LAUNCHER_LENGTH = 1.07f;
	constexpr float REAR_LAUNCHER_OFFSET = 2.0f;
	constexpr float REAR_TRAP_SCALE = 1.20f;
	constexpr int REAR_TRAP_PENETRATION_BASE = 360;
	constexpr int REAR_TRAP_PENETRATION_PER_POINT = 270;
	constexpr int REAR_RELOAD_TICKS[] = {45, 42, 38, 35, 32, 29, 27, 24};

	constexpr int BARREL_COUNT = sizeof(BARRELS) / sizeof(BARRELS[0]);
	constexpr float BULLET_SIZE = 0.5f;
	constexpr float SPREAD_DEGREES = 1.25f;
	// Wiki掲載値: https://diepio.fandom.com/wiki/Gunner
	// Damage 3.5+1.5/pt, penetration 1+0.75/pt, speed 1.1x Tank.
	constexpr float BULLET_DAMAGE_MULTIPLIER = 0.5f;
	constexpr float BULLET_PENETRATION_MULTIPLIER = 0.5f;
	constexpr float BULLET_SPEED_MULTIPLIER = 1.1f;
}
