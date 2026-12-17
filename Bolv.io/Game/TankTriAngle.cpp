#include "stdafx.h"
#include "TankVisual.h"
#include "TankWeapon.h"
#include "TankStatsFormula.h"
#include "Player.h"
#include <cmath>

void TankVisual::UpdateRearPropulsion(const Vector3& direction)
{
	const Vector3 right(direction.z, 0.0f, -direction.x);
	constexpr float frontWidth = TankStatsFormula::TRI_ANGLE_FRONT_WIDTH;
	m_barrelRender1.SetScale(Vector3(frontWidth, frontWidth, TankStatsFormula::TRI_ANGLE_FRONT_LENGTH) * m_levelScale);

	const auto setPair = [&](RecoilBarrelRender& left, RecoilBarrelRender& rightBarrel, float angle, float width, float length)
	{
		const float radians = angle * 3.14159265f / 180.0f;
		const Vector3 forward = direction * std::cos(radians);
		const Vector3 lateral = right * std::sin(radians);
		const Vector3 scale = Vector3(width, width, length) * m_levelScale;
		left.SetRotation(CreateBarrelRotation(forward - lateral));
		left.SetScale(scale);
		rightBarrel.SetRotation(CreateBarrelRotation(forward + lateral));
		rightBarrel.SetScale(scale);
	};
	setPair(m_barrelRender2, m_barrelRender3, TankStatsFormula::TRI_ANGLE_REAR_ANGLE,
	        TankStatsFormula::TRI_ANGLE_REAR_WIDTH, TankStatsFormula::TRI_ANGLE_REAR_LENGTH);
	if (m_tankClass == PlayerEvolution::Booster)
		setPair(m_barrelRender4, m_barrelRender5, TankStatsFormula::BOOSTER_OUTER_REAR_ANGLE,
		        TankStatsFormula::BOOSTER_OUTER_REAR_WIDTH, TankStatsFormula::BOOSTER_OUTER_REAR_LENGTH);
	else if (m_tankClass == PlayerEvolution::Fighter)
		setPair(m_barrelRender4, m_barrelRender5, TankStatsFormula::FIGHTER_SIDE_ANGLE,
		        TankStatsFormula::FIGHTER_SIDE_WIDTH, TankStatsFormula::FIGHTER_SIDE_LENGTH);
}

void TankWeapon::UpdateRearPropulsion(const Player& player, const Vector3& playerPosition, const Vector3& aimDirection,
                                      float deltaTime, bool fireHeld, PlayerEvolution::TankClass tankClass)
{
	constexpr float rearHoldDelay = 0.12f;
	constexpr float rearBulletSize = 0.85f;
	if (m_triAngleRearReload > 0.0f)
		m_triAngleRearReload -= deltaTime;
	if (m_fighterSideReload > 0.0f)
		m_fighterSideReload -= deltaTime;

	if (!fireHeld || aimDirection.x * aimDirection.x + aimDirection.z * aimDirection.z <= 0.0001f)
	{
		m_triAngleHoldTime = 0.0f;
		m_remainingTime = std::fmax(0.0f, m_remainingTime);
		m_triAngleRearReload = std::fmax(0.0f, m_triAngleRearReload);
		m_fighterSideReload = std::fmax(0.0f, m_fighterSideReload);
		return;
	}

	const float interval = player.GetStats().GetReloadInterval();
	if (m_remainingTime <= 0.0f)
	{
		Fire(playerPosition, aimDirection, 0.0f, 0.0f, 1.0f, TankStatsFormula::TRI_ANGLE_FRONT_LENGTH, 1.0f, 0.25f);
		m_remainingTime = m_remainingTime > -interval ? interval + m_remainingTime : interval;
	}

	m_triAngleHoldTime = std::fmin(rearHoldDelay, m_triAngleHoldTime + deltaTime);
	if (m_triAngleHoldTime < rearHoldDelay)
	{
		m_triAngleRearReload = std::fmax(0.0f, m_triAngleRearReload);
		m_fighterSideReload = std::fmax(0.0f, m_fighterSideReload);
		return;
	}
	if (m_triAngleRearReload <= 0.0f)
	{
		for (const float side : {-1.0f, 1.0f})
		{
			Fire(playerPosition, aimDirection, 0.0f, side * TankStatsFormula::TRI_ANGLE_REAR_ANGLE,
			     rearBulletSize, TankStatsFormula::TRI_ANGLE_REAR_LENGTH, 0.20f, 2.4f);
			if (tankClass == PlayerEvolution::Booster)
				Fire(playerPosition, aimDirection, 0.0f, side * TankStatsFormula::BOOSTER_OUTER_REAR_ANGLE,
				     rearBulletSize, TankStatsFormula::BOOSTER_OUTER_REAR_LENGTH, 0.20f, 1.8f);
		}
		m_triAngleRearReload = m_triAngleRearReload > -interval ? interval + m_triAngleRearReload : interval;
	}
	if (tankClass == PlayerEvolution::Fighter && m_fighterSideReload <= 0.0f)
	{
		const float sideInterval = interval * (100.0f / 66.0f);
		for (const float side : {-1.0f, 1.0f})
			Fire(playerPosition, aimDirection, 0.0f, side * TankStatsFormula::FIGHTER_SIDE_ANGLE,
			     0.95f, TankStatsFormula::FIGHTER_SIDE_LENGTH, 0.80f, 0.25f);
		m_fighterSideReload = m_fighterSideReload > -sideInterval ? sideInterval + m_fighterSideReload : sideInterval;
	}
}
