#pragma once

#include <cmath>

namespace ArenaBounds
{
	constexpr float HALF_SIZE = 1500.0f;
	constexpr float PENTAGON_NEST_RADIUS = 535.0f;
	constexpr float CRASHER_PATROL_RADIUS = PENTAGON_NEST_RADIUS - 45.0f;
	constexpr float PLAYER_SPAWN_Z = -1050.0f;
	constexpr float WALL_THICKNESS = 50.0f;
	constexpr float WALL_HEIGHT = 100.0f;

	inline bool ClipAxis(float start, float travel, float low, float high, float& enter, float& exit)
	{
		if (std::fabs(travel) < 0.00001f)
			return start >= low && start <= high;

		const float a = (low - start) / travel;
		const float b = (high - start) / travel;
		enter = std::fmax(enter, std::fmin(a, b));
		exit = std::fmin(exit, std::fmax(a, b));
		return enter <= exit;
	}

	// Limit the collision segment to the first contact with the floor or a wall.
	inline bool ClipProjectile(const Vector3& start, Vector3& end, float radius)
	{
		const Vector3 travel = end - start;
		float firstHit = 2.0f;
		if (travel.y < 0.0f && end.y <= radius)
			firstHit = std::fmax(0.0f, (radius - start.y) / travel.y);

		constexpr float outer = HALF_SIZE + WALL_THICKNESS;
		const float walls[][4] = {
		    {-outer, outer, HALF_SIZE, outer},
		    {-outer, outer, -outer, -HALF_SIZE},
		    {HALF_SIZE, outer, -HALF_SIZE, HALF_SIZE},
		    {-outer, -HALF_SIZE, -HALF_SIZE, HALF_SIZE}
		};
		for (const auto& wall : walls)
		{
			float enter = 0.0f;
			float exit = std::fmin(1.0f, firstHit);
			if (ClipAxis(start.x, travel.x, wall[0] - radius, wall[1] + radius, enter, exit) &&
			    ClipAxis(start.y, travel.y, -radius, WALL_HEIGHT + radius, enter, exit) &&
			    ClipAxis(start.z, travel.z, wall[2] - radius, wall[3] + radius, enter, exit))
				firstHit = enter;
		}

		if (firstHit > 1.0f)
			return false;

		end = start + travel * firstHit;
		return true;
	}
}
