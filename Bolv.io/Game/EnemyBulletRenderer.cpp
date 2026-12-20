#include "stdafx.h"
#include "EnemyBulletRenderer.h"
#include "EnemyBullet.h"

#include <cmath>

namespace
{
	using Kind = EnemyBullet::Kind;

	int Batch(Kind kind)
	{
		switch (kind)
		{
		case Kind::Trap: return 1;
		case Kind::Drone: case Kind::BattleshipDrone: return 2;
		case Kind::SquareDrone: return 3;
		default: return 0;
		}
	}
}

bool EnemyBulletRenderer::Start()
{
	const char* models[] = {"Assets/modelData/tank/EnemyBullet.tkm", "Assets/modelData/boss/DefenderTrap.tkm",
	                        "Assets/modelData/shape/ShapeTriangle.tkm", "Assets/modelData/shape/ShapeBox.tkm"};
	for (int batch = 0; batch < BATCH_COUNT; ++batch)
	{
		const int capacity = batch == 0 ? MAX_INSTANCE : AUXILIARY_CAPACITY;
		if (batch != 0)
			m_models[batch].Init(models[batch], nullptr, 0, enModelUpAxisY, true, capacity, false,
			                     "Assets/shader/preProcess/EnemyDroneSurface.fx");
		else
			m_models[batch].Init(models[batch], nullptr, 0, enModelUpAxisY, true, capacity, false);
		for (int i = 0; i < capacity; ++i)
			m_models[batch].RemoveInstance(i);
	}
	return true;
}

void EnemyBulletRenderer::Render(RenderContext& rc)
{
	int counts[BATCH_COUNT] = {};
	QueryGOs<EnemyBullet>("enemyBullet", [&](EnemyBullet* bullet)
	{
		if (!bullet || bullet->IsBossProjectile() || bullet->IsDead())
			return true;

		const int batch = Batch(bullet->GetKind());
		const int capacity = batch == 0 ? MAX_INSTANCE : AUXILIARY_CAPACITY;
		if (counts[batch] >= capacity)
			return true;
		const auto& forward = bullet->GetDirection();
		Quaternion rotation = Quaternion::Identity;
		rotation.SetRotationDeg(Vector3::AxisY, std::atan2(forward.x, forward.z) * 57.29578f + 180.0f);
		const float scale = bullet->GetLevelScale();
		Vector3 position = bullet->GetPosition();
		if (batch == 3)
			position += forward * (21.0f * scale);
		m_models[batch].UpdateInstancingData(counts[batch]++, position, rotation, Vector3(scale, scale, scale));
		return true;
	});
	for (int batch = 0; batch < BATCH_COUNT; ++batch)
	{
		for (int i = counts[batch]; i < m_previousCounts[batch]; ++i)
			m_models[batch].RemoveInstance(i);
		m_previousCounts[batch] = counts[batch];
		if (counts[batch] > 0)
			m_models[batch].Draw(rc);
	}
}
