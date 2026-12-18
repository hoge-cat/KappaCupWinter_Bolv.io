#include "stdafx.h"
#include "TankWeapon.h"
#include "TankStatsFormula.h"

namespace
{
	const float ASSASSIN_MUZZLE_DISTANCE_MULTIPLIER = 1.32f;
} // namespace

// FireAssassin
void TankWeapon::FireAssassin(const Vector3& playerPosition, const Vector3& aimDirection)
{
	Fire(playerPosition, aimDirection, 0.0f, 0.0f);

	m_twinFireLeft = true;
}

// GetAssassinBulletSpeedMultiplier
float TankWeapon::GetAssassinBulletSpeedMultiplier() const
{
	return TankStatsFormula::GetSniperBulletSpeedMultiplier();
}

// GetAssassinMuzzleDistanceMultiplier
float TankWeapon::GetAssassinMuzzleDistanceMultiplier() const
{
	return ASSASSIN_MUZZLE_DISTANCE_MULTIPLIER;
}
