#include "stdafx.h"
#include "TankVisual.h"
#include "TrapperSettings.h"
#include <algorithm>
#include <cmath>

void TankVisual::UpdatePeripheralTurrets(const Vector3& position, const Vector3& forward,
                             const std::array<Vector3, 5>* directions)
{
	const Vector3 center = position + Vector3::AxisY * ((30.0f + TrapperSettings::AUTO3_TURRET_HEIGHT) * m_levelScale);
	const float ballScale = TrapperSettings::AUTO3_TURRET_BASE_SCALE * m_levelScale;
	const float width = TrapperSettings::AUTO3_BARREL_WIDTH;
	auto barrels = GetBarrels();
	const int count = PlayerEvolution::GetPeripheralTurretCount(m_tankClass);
	for (int i = 0; i < count; ++i)
	{
		const Vector3 outward = TrapperSettings::GetPeripheralTurretDirection(forward, i, count);
		const Vector3 pivot = center + outward * (TrapperSettings::AUTO3_TURRET_OFFSET * m_levelScale);
		const Vector3& aim = directions && (*directions)[i].LengthSq() > 0.0f ? (*directions)[i] : outward;
		auto& base = m_peripheralTurretBases[i];
		base.SetPosition(pivot);
		base.SetScale(ballScale, ballScale, ballScale);
		base.Update();
		auto& barrel = *barrels[i];
		barrel.SetPosition(pivot);
		barrel.SetRotation(CreateBarrelRotation(aim));
		barrel.SetScale(Vector3(width, width, TrapperSettings::AUTO3_BARREL_LENGTH) * m_levelScale);
		barrel.Update();
	}
}

void TankVisual::UpdateAutoTurret(const Vector3& position, const Vector3& direction)
{
	const float height = (30.0f + TrapperSettings::AUTO_TURRET_HEIGHT) * m_levelScale;
	const Vector3 turretPosition = position + Vector3::AxisY * height;
	const float baseScale = TrapperSettings::AUTO_TURRET_BASE_SCALE * m_levelScale;
	m_autoTurretBase.SetPosition(turretPosition);
	m_autoTurretBase.SetScale(baseScale, baseScale, baseScale);
	m_autoTurretBase.Update();
	m_autoTurretBarrel.SetPosition(turretPosition);
	m_autoTurretBarrel.SetRotation(CreateBarrelRotation(direction, true));
	m_autoTurretBarrel.SetScale(Vector3(TrapperSettings::AUTO_TURRET_BARREL_WIDTH,
	    TrapperSettings::AUTO_TURRET_BARREL_WIDTH, TrapperSettings::AUTO_TURRET_BARREL_LENGTH) * m_levelScale);
	m_autoTurretBarrel.Update();
}

void TankVisual::RenderAutoTurret(RenderContext& rc)
{
	m_autoTurretBarrel.Draw(rc);
	m_autoTurretBase.Draw(rc);
}
