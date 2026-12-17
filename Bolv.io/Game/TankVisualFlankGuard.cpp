#include "stdafx.h"
#include "TankVisual.h"
#include "TankStatsFormula.h"
#include <cmath>

// UpdateFlankGuard
void TankVisual::UpdateFlankGuard(const Vector3& direction)
{
	// 後ろ方向
	Vector3 backward = direction * -1.0f;

	backward.y = 0.0f;

	// 後方砲身の回転
	const Quaternion backwardRotation = CreateBarrelRotation(backward);

	m_barrelRender2.SetRotation(backwardRotation);
	m_barrelRender2.SetScale(Vector3(1.0f, 1.0f, TankStatsFormula::FLANK_GUARD_REAR_LENGTH) * m_levelScale);
}

// RenderFlankGuard
void TankVisual::RenderFlankGuard(RenderContext& rc)
{
	// 前方砲身。
	m_barrelRender1.Draw(rc);

	// 後方砲身。
	m_barrelRender2.Draw(rc);
}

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
