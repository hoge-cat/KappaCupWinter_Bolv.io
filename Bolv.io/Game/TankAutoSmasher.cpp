#include "stdafx.h"
#include "TankWeapon.h"
#include "TankStatsFormula.h"

float TankWeapon::GetAutoSmasherTurretDamage(int level, int maxLevel)
{
	return TankStatsFormula::GetBulletDamage(level, maxLevel) * 0.30f;
}
