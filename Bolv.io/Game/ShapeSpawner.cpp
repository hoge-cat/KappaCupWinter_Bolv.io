#include "stdafx.h"
#include "ShapeSpawner.h"
#include "ArenaBounds.h"
#include "ShapeBox.h"
#include <random>

void ShapeSpawner::CreateShapes()
{
	Clear();

	std::mt19937 random(std::random_device{}());
	std::uniform_real_distribution<float> coordinate(-1400.0f, 1400.0f);

	std::vector<Vector3> positions;
	const auto spawnRing = [&](ShapeBox::Type type, int count, float radius, float phase)
	{
		for (int i = 0; i < count; ++i)
		{
			const float angle = phase + 6.2831853f * i / count;
			const Vector3 position(std::cos(angle) * radius, 0.0f, std::sin(angle) * radius - 21.0f);
			if (auto* shape = NewGO<ShapeBox>(0, "shapeBox"))
			{
				shape->SetType(type);
				shape->SetNestSpawn(position);
				m_shapes.push_back(shape);
			}
		}
	};
	spawnRing(ShapeBox::Type::AlphaPentagon, 1, 0.0f, 0.0f);
	spawnRing(ShapeBox::Type::Pentagon, 5, 235.0f, 0.0f);
	spawnRing(ShapeBox::Type::Pentagon, 7, 380.0f, 0.25f);
	constexpr float crasherRadius = ArenaBounds::PENTAGON_NEST_RADIUS - 45.0f;
	spawnRing(ShapeBox::Type::Crasher, 2, crasherRadius, 0.785398f);
	spawnRing(ShapeBox::Type::LargeCrasher, 1, crasherRadius, 2.356194f);

	for (int i = 0; i < 30; ++i)
	{
		// 配置候補を最大100回探す。
		for (int attempt = 0; attempt < 100; ++attempt)
		{
			const Vector3 position(coordinate(random), 0.0f, coordinate(random));

			// 通常図形の初期配置は集合地帯の外に置く。
			constexpr float outerSpawnRadius = ArenaBounds::PENTAGON_NEST_RADIUS + 100.0f;
			if (position.x * position.x + position.z * position.z < outerSpawnRadius * outerSpawnRadius)
			{
				continue;
			}
			const float spawnZ = position.z + 21.0f - ArenaBounds::PLAYER_SPAWN_Z;
			if (position.x * position.x + spawnZ * spawnZ < 150.0f * 150.0f)
			{
				continue;
			}

			bool tooClose = false;

			for (const Vector3& other : positions)
			{
				const float dx = position.x - other.x;
				const float dz = position.z - other.z;

				if (dx * dx + dz * dz < 120.0f * 120.0f)
				{
					tooClose = true;
					break;
				}
			}

			if (tooClose)
			{
				continue;
			}

			ShapeBox* shape = NewGO<ShapeBox>(0, "shapeBox");

			if (shape != nullptr)
			{
				// 合計30個を維持。四角形18・三角形8・五角形4を配置する。
				const auto type =
				    i < 18 ? ShapeBox::Type::Square : (i < 26 ? ShapeBox::Type::Triangle : ShapeBox::Type::Pentagon);
				shape->SetType(type);
				shape->SetPosition(position);
				m_shapes.push_back(shape);
				positions.push_back(position);
			}

			break;
		}
	}
}

void ShapeSpawner::Clear()
{
	for (ShapeBox* shape : m_shapes)
	{
		DeleteGO(shape);
	}

	m_shapes.clear();
}
