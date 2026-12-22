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
	    {-8.0f, 0.68f, 1.12f}, {8.0f, 0.68f, 1.12f}, {-19.3f, 0.34f, 0.95f}, {19.3f, 0.34f, 0.95f}
	};

	constexpr Barrel TRAPPER_BARRELS[] = {{-6.0f, 0.54f, 1.0f}, {6.0f, 0.54f, 1.0f}};
	constexpr int TRAPPER_BARREL_COUNT = sizeof(TRAPPER_BARRELS) / sizeof(TRAPPER_BARRELS[0]);
	constexpr float TRAPPER_BULLET_SIZE = 0.45f;
	// 前方2門の1周期あたりの反動をGunnerの4門の約2倍にする。
	constexpr float TRAPPER_SHOT_RECOIL_MULTIPLIER = 2.22f;
	constexpr float REAR_LAUNCHER_WIDTH = 1.45f;
	constexpr float REAR_LAUNCHER_LENGTH = 1.07f;
	constexpr int REAR_TRAP_PENETRATION_BASE = 360;
	constexpr int REAR_TRAP_PENETRATION_PER_POINT = 270;

	constexpr int BARREL_COUNT = sizeof(BARRELS) / sizeof(BARRELS[0]);
	constexpr float BULLET_SIZE = 0.5f;
	constexpr float SPREAD_DEGREES = 1.25f;
	// Wiki掲載値: https://diepio.fandom.com/wiki/Gunner
	// Damage 3.5+1.5/pt, penetration 1+0.75/pt, speed 1.1x Tank.
	constexpr float BULLET_DAMAGE_MULTIPLIER = 0.5f;
	constexpr float AUTO_GUNNER_MAIN_DAMAGE_MULTIPLIER = 0.225f;
	constexpr float AUTO_GUNNER_TURRET_DAMAGE_MULTIPLIER = 0.30f;
	constexpr float AUTO_GUNNER_ACQUIRE_RANGE = 650.0f;
	constexpr float AUTO_GUNNER_TRACK_RANGE = 1050.0f;
	constexpr float BULLET_PENETRATION_MULTIPLIER = 0.5f;
	constexpr float BULLET_SPEED_MULTIPLIER = 1.1f;
}
