#include "stdafx.h"
#include "TankVisual.h"
#include "SprayerShotPattern.h"

// UpdateMachineGun
void TankVisual::UpdateMachineGun()
{
	// Sprayerの外側砲身と同じ寸法を使う。
	const Vector3 machineGunScale(m_levelScale * SprayerShotPattern::LARGE_BARREL_WIDTH,
	                              m_levelScale * SprayerShotPattern::LARGE_BARREL_WIDTH,
	                              m_levelScale * SprayerShotPattern::LARGE_BARREL_LENGTH);

	m_machineGunBarrelRender.SetScale(machineGunScale);
}

// RenderMachineGun
void TankVisual::RenderMachineGun(RenderContext& rc)
{
	m_machineGunBarrelRender.Draw(rc);
}