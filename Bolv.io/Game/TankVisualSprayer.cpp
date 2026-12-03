#include "stdafx.h"
#include "TankVisual.h"
#include "SprayerShotPattern.h"

void TankVisual::UpdateSprayer(const Vector3& direction)
{
	// 外側の円錐台と、先へ伸びる細い円柱を同じ方向へ向ける。
	const Quaternion rotation = CreateBarrelRotation(direction);
	m_machineGunBarrelRender.SetRotation(rotation);
	m_barrelRender1.SetRotation(rotation);
	m_machineGunBarrelRender.SetScale(Vector3(m_levelScale * SprayerShotPattern::LARGE_BARREL_WIDTH,
	                                          m_levelScale * SprayerShotPattern::LARGE_BARREL_WIDTH,
	                                          m_levelScale * SprayerShotPattern::LARGE_BARREL_LENGTH));
	m_barrelRender1.SetScale(Vector3(m_levelScale * SprayerShotPattern::SMALL_BARREL_WIDTH,
	                                 m_levelScale * SprayerShotPattern::SMALL_BARREL_WIDTH,
	                                 m_levelScale * SprayerShotPattern::SMALL_BARREL_LENGTH));
}

void TankVisual::RenderSprayer(RenderContext& rc)
{
	m_machineGunBarrelRender.Draw(rc);
	m_barrelRender1.Draw(rc);
}
