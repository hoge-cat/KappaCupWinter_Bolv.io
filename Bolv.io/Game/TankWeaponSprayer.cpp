#include "stdafx.h"
#include "TankWeapon.h"

#include <cstdlib>

void TankWeapon::FireSprayer(const Vector3& position, const Vector3& direction, int reloadLevel)
{
	const SprayerShotPattern::Shots shots = m_sprayerPattern.ConsumeShots(reloadLevel);
	for (int barrel = 0; barrel < 2; ++barrel)
	{
		const bool smallShot = barrel == 1;
		if (smallShot ? !shots.smallShot : !shots.large)
		{
			continue;
		}
		const float random = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
		const float spread = (random * 2.0f - 1.0f) * SprayerShotPattern::GetSpreadDegrees(smallShot);
		const float size = smallShot ? SprayerShotPattern::SMALL_BULLET_SIZE : 1.0f;
		Fire(position, direction, 0.0f, spread, size, SprayerShotPattern::GetMuzzleDistanceMultiplier(smallShot),
		     SprayerShotPattern::GetDamageMultiplier(smallShot));
	}
}
