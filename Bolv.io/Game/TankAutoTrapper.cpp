#include "stdafx.h"
#include "TankWeapon.h"
#include "TankStatsFormula.h"

float TankWeapon::GetAutoTrapperTurretDamage(int level)
{
	return TankStatsFormula::GetBulletDamage(level) * 0.3f;
}
