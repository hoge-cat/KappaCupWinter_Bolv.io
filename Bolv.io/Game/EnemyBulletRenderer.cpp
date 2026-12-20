#include "stdafx.h"
#include "EnemyBulletRenderer.h"
#include "EnemyBullet.h"
#include "TankStatsFormula.h"

#include <cmath>

namespace
{
	using Kind = EnemyBullet::Kind;
	constexpr int FACTORY_BATCH = 4;

	int Batch(Kind kind)
	{
		switch (kind)
		{
		case Kind::Trap: return 1;
		case Kind::Drone: case Kind::BattleshipDrone: return 2;
		case Kind::SquareDrone: return 3;
		case Kind::FactoryDrone: return FACTORY_BATCH;
		default: return 0;
		}
	}
}

bool EnemyBulletRenderer::Start()
{
	const char* models[] = {"Assets/modelData/tank/EnemyBullet.tkm", "Assets/modelData/boss/DefenderTrap.tkm",
	                        "Assets/modelData/shape/ShapeTriangle.tkm", "Assets/modelData/shape/ShapeBox.tkm",
	                        "Assets/modelData/tank/TankBody.tkm"};
	constexpr const char* enemyColor = "Assets/shader/preProcess/EnemyDroneSurface.fx";
	for (int batch = 0; batch < BATCH_COUNT; ++batch)
	{
		const int capacity = batch == 0 ? MAX_INSTANCE : AUXILIARY_CAPACITY;
		if (batch != 0)
			m_models[batch].Init(models[batch], nullptr, 0, batch == FACTORY_BATCH ? enModelUpAxisZ : enModelUpAxisY,
			                     true, capacity, false, enemyColor);
		else
			m_models[batch].Init(models[batch], nullptr, 0, enModelUpAxisY, true, capacity, false);
		for (int i = 0; i < capacity; ++i)
			m_models[batch].RemoveInstance(i);
	}
	m_factoryBarrels.Init("Assets/modelData/tank/TankBarrel.tkm", nullptr, 0, enModelUpAxisZ,
	                      true, AUXILIARY_CAPACITY, false);
	m_skimmerBarrels.Init("Assets/modelData/tank/SkimmerShellBarrel.tkm", nullptr, 0, enModelUpAxisZ,
	                      true, AUXILIARY_CAPACITY, false, enemyColor);
	m_rocketNozzles.Init("Assets/modelData/tank/RocketeerNozzle.tkm", nullptr, 0, enModelUpAxisZ,
	                     true, AUXILIARY_CAPACITY, false, enemyColor);
	for (int i = 0; i < AUXILIARY_CAPACITY; ++i)
	{
		m_factoryBarrels.RemoveInstance(i);
		m_skimmerBarrels.RemoveInstance(i);
		m_rocketNozzles.RemoveInstance(i);
	}
	return true;
}

void EnemyBulletRenderer::Render(RenderContext& rc)
{
	int counts[BATCH_COUNT] = {};
	const int previousFactoryCount = m_previousCounts[FACTORY_BATCH];
	int skimmerBarrels = 0;
	int rocketNozzles = 0;
	QueryGOs<EnemyBullet>("enemyBullet", [&](EnemyBullet* bullet)
	{
		if (!bullet || bullet->IsBossProjectile() || bullet->IsDead())
			return true;

		const int batch = Batch(bullet->GetKind());
		const int capacity = batch == 0 ? MAX_INSTANCE : AUXILIARY_CAPACITY;
		if (counts[batch] >= capacity)
			return true;
		const auto& forward = bullet->GetKind() == Kind::FactoryDrone ? bullet->GetFactoryFacing() : bullet->GetDirection();
		Quaternion rotation = Quaternion::Identity;
		rotation.SetRotationDeg(Vector3::AxisY, std::atan2(forward.x, forward.z) * 57.29578f + (batch == 3 ? 0.0f : 180.0f));
		const float scale = bullet->GetLevelScale();
		Vector3 position = bullet->GetPosition();
		if (batch == 3)
			position -= forward * 21.0f;
		const Vector3 uniformScale(scale, scale, scale);
		const int slot = counts[batch]++;
		m_models[batch].UpdateInstancingData(slot, position, rotation, uniformScale);
		switch (bullet->GetKind())
		{
		case Kind::FactoryDrone:
			m_factoryBarrels.UpdateInstancingData(slot, position, rotation, uniformScale);
			break;
		case Kind::SkimmerShell:
			if (skimmerBarrels + 2 <= AUXILIARY_CAPACITY)
			{
				constexpr float width = TankStatsFormula::SKIMMER_PROJECTILE_BARREL_WIDTH;
				const Vector3 barrelScale = Vector3(width, width, TankStatsFormula::SKIMMER_PROJECTILE_BARREL_LENGTH) * scale;
				const float yaw = bullet->GetPayloadAngle() * 57.29578f + 180.0f;
				for (int i = 0; i < 2; ++i)
				{
					rotation.SetRotationDeg(Vector3::AxisY, yaw + i * 180.0f);
					m_skimmerBarrels.UpdateInstancingData(skimmerBarrels++, position, rotation, barrelScale);
				}
			}
			break;
		case Kind::Rocket:
			if (rocketNozzles < AUXILIARY_CAPACITY)
			{
				rotation.SetRotationDeg(Vector3::AxisY, std::atan2(forward.x, forward.z) * 57.29578f);
				m_rocketNozzles.UpdateInstancingData(rocketNozzles++, position, rotation, uniformScale);
			}
			break;
		default: break;
		}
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
	for (int i = counts[FACTORY_BATCH]; i < previousFactoryCount; ++i)
		m_factoryBarrels.RemoveInstance(i);
	for (int i = skimmerBarrels; i < m_previousSkimmerBarrels; ++i)
		m_skimmerBarrels.RemoveInstance(i);
	for (int i = rocketNozzles; i < m_previousRocketNozzles; ++i)
		m_rocketNozzles.RemoveInstance(i);
	m_previousSkimmerBarrels = skimmerBarrels;
	m_previousRocketNozzles = rocketNozzles;
	if (counts[FACTORY_BATCH] > 0)
		m_factoryBarrels.Draw(rc);
	if (skimmerBarrels > 0)
		m_skimmerBarrels.Draw(rc);
	if (rocketNozzles > 0)
		m_rocketNozzles.Draw(rc);
}
