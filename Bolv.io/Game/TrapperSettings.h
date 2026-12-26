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

	inline Vector3 GetFactoryStandby(const Vector3& center, int slot, float scale)
	{
		const float angle = slot * 6.28318531f / FACTORY_DRONE_LIMIT;
		return center + Vector3(std::sin(angle), 0.0f, std::cos(angle)) * (110.0f * scale);
	}

	struct FactoryCourse
	{
		Vector3 destination;
		Vector3 aim;
	};

	inline FactoryCourse GetFactoryCourse(const Vector3& position, const Vector3& focus, const Vector3& forward,
	                                     float scale, bool repel = false, float commandDistance = 0.0f)
	{
		Vector3 toward = focus - position;
		toward.y = 0.0f;
		const float distance = toward.Length();
		toward = distance > 0.001f ? toward * (1.0f / distance) : forward;
		const float separation = 110.0f * scale;
		Vector3 destination = focus - toward * separation;
		if (repel && distance < 55.0f * scale)
			destination = focus;
		else if (repel && distance > 240.0f * scale)
			destination = position - toward * commandDistance;
		else if (repel || distance <= separation * 1.4f)
			destination += Vector3(-toward.z, 0.0f, toward.x) * (75.0f * scale);
		return {destination, toward * (repel ? -1.0f : 1.0f)};
	}

	inline Vector3 GetDroneSeparation(Vector3 away, float clearance, float overlapSign)
	{
		away.y = 0.0f;
		const float gap = away.Length();
		if (gap >= clearance)
			return Vector3::Zero;
		const Vector3 direction = gap > 0.001f ? away * (1.0f / gap) : Vector3::AxisX * overlapSign;
		return direction * ((clearance - gap) / clearance);
	}

	inline void UpdateDroneSteering(const Vector3& offset, const Vector3& separation, float speed, float deltaTime,
	                               Vector3& velocity, Vector3& direction)
	{
		const float distance = offset.Length();
		Vector3 desired = distance > 0.01f ? offset * std::fmin(2.5f, speed / distance) : Vector3::Zero;
		desired += separation * (speed * 2.0f);
		const float desiredSpeed = desired.Length();
		if (desiredSpeed > speed)
			desired *= speed / desiredSpeed;
		velocity += (desired - velocity) * (1.0f - std::exp(-5.5f * deltaTime));
		if (velocity.LengthSq() > 4.0f)
		{
			const float yaw = std::atan2(direction.x, direction.z);
			const float targetYaw = std::atan2(velocity.x, velocity.z);
			const float difference = std::remainder(targetYaw - yaw, 6.28318531f);
			const float maxTurn = 5.0f * deltaTime;
			const float nextYaw = yaw + std::fmax(-maxTurn, std::fmin(maxTurn, difference));
			direction = Vector3(std::sin(nextYaw), 0.0f, std::cos(nextYaw));
		}
	}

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
