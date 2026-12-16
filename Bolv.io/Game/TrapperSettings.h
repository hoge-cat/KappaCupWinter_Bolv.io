#pragma once

#include <cmath>

namespace TrapperSettings
{
	constexpr float LAUNCHER_WIDTH = 1.25f;
	constexpr float LAUNCHER_LENGTH = 0.95f;
	constexpr float LAUNCHER_OFFSET = 7.0f;
	constexpr float LAUNCHER_TIP = 40.0f;
	constexpr float LAUNCHER_MUZZLE_RADIUS = 15.0f;
	constexpr float MEGA_LAUNCHER_WIDTH = 1.70f;
	constexpr float MEGA_LAUNCHER_LENGTH = 1.32f;
	constexpr float MEGA_LAUNCHER_OFFSET = -3.0f;
	constexpr float AUTO3_TURRET_OFFSET = 22.0f;
	constexpr float AUTO3_TURRET_HEIGHT = 0.0f;
	constexpr float AUTO3_TURRET_BASE_SCALE = 0.46f;
	constexpr float AUTO3_BARREL_WIDTH = 0.74f;
	constexpr float AUTO3_BARREL_LENGTH = 0.57f;
	constexpr float AUTO3_BULLET_SCALE = 0.8f;
	constexpr float AUTO_TURRET_HEIGHT = 28.0f;
	constexpr float AUTO_TURRET_BASE_SCALE = 0.55f;
	constexpr float AUTO_TURRET_BARREL_WIDTH = 0.55f;
	constexpr float AUTO_TURRET_BARREL_LENGTH = 0.62f;
	constexpr float DRONE_SPAWNER_WIDTH = 1.35f;
	constexpr float DRONE_SPAWNER_LENGTH = 0.84f;
	constexpr float DRONE_SPAWNER_OFFSET = 3.0f;
	constexpr float DRONE_SPAWNER_TIP = 50.0f;
	constexpr float DRONE_MODEL_SCALE = 0.36f;
	constexpr int DRONE_LIMIT = 2;
	constexpr float TRI_LAUNCHER_ANGLE = 120.0f;
	constexpr int TRI_LAUNCHER_COUNT = 3;

	constexpr int OVERSEER_DRONE_LIMIT = 8;
	constexpr int NECROMANCER_MAX_DRONES = 34;
	constexpr float NECROMANCER_BODY_SCALE = 2.0f;
	constexpr float NECROMANCER_SIDE_WIDTH = 1.85f;
	constexpr float NECROMANCER_SIDE_HEIGHT = 1.85f;
	constexpr float NECROMANCER_SIDE_LENGTH = 0.816f;
	constexpr float NECROMANCER_SIDE_OFFSET = 36.34f;
	constexpr float FACTORY_SPAWNER_LENGTH = 0.816f;
	constexpr float FACTORY_SPAWNER_OFFSET = 36.34f;

	inline int GetNecromancerDroneLimit(int reloadLevel)
	{
		return 20 + 2 * reloadLevel;
	}

	inline Vector3 GetOverseerSpawnerDirection(const Vector3& forward, int index)
	{
		const Vector3 side(forward.z, 0.0f, -forward.x);
		return index % 2 == 0 ? side : side * -1.0f;
	}

	inline Vector3 GetManualSpawnerDirection(const Vector3& forward, int index, bool overlord)
	{
		if (!overlord)
			return GetOverseerSpawnerDirection(forward, index);

		const Vector3 side = GetOverseerSpawnerDirection(forward, 0);
		const float forwardSign = index < 2 ? 1.0f : -1.0f;
		const float sideSign = index % 2 == 0 ? 1.0f : -1.0f;
		return (forward * forwardSign + side * sideSign) * 0.70710678f;
	}

	constexpr int FACTORY_DRONE_LIMIT = 6;
	constexpr float FACTORY_DRONE_SCALE = 0.46f;

	constexpr int TRIANGLE_DRONE_RENDER_LIMIT = 128;
	constexpr float BATTLESHIP_DRONE_SCALE = 0.20f;
	constexpr float BATTLESHIP_SPAWNER_WIDTH = 0.76f;
	constexpr float BATTLESHIP_SPAWNER_LENGTH = 0.68f;
	constexpr float BATTLESHIP_SPAWNER_HEIGHT = 0.76f;
	constexpr float BATTLESHIP_SPAWNER_OFFSET = 29.0f;
	constexpr float BATTLESHIP_SPAWNER_SPACING = 11.5f;

	inline Vector3 GetBattleshipSpawnerDirection(const Vector3& forward, int index)
	{
		return GetOverseerSpawnerDirection(forward, index % 2);
	}

	inline Vector3 GetBattleshipSpawnerPosition(const Vector3& center, const Vector3& forward, int index, float scale)
	{
		return center + (GetOverseerSpawnerDirection(forward, index % 2) * BATTLESHIP_SPAWNER_OFFSET +
		                 forward * (index < 2 ? BATTLESHIP_SPAWNER_SPACING : -BATTLESHIP_SPAWNER_SPACING)) * scale;
	}

	inline Vector3 GetPeripheralTurretDirection(const Vector3& forward, int index, int count)
	{
		const float radians = 6.28318531f * index / count;
		const float cosine = std::cos(radians);
		const float sine = std::sin(radians);
		return Vector3(forward.x * cosine + forward.z * sine, 0.0f,
		               -forward.x * sine + forward.z * cosine);
	}

	inline Vector3 GetTriDirection(const Vector3& forward, int launcherIndex)
	{
		const float radians = TRI_LAUNCHER_ANGLE * launcherIndex * 3.14159265f / 180.0f;
		const float cosine = std::cos(radians);
		const float sine = std::sin(radians);
		return Vector3(forward.x * cosine + forward.z * sine, 0.0f,
		               -forward.x * sine + forward.z * cosine);
	}
}
