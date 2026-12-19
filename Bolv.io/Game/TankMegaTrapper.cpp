#include "stdafx.h"
#include "TankWeapon.h"
#include "TankStatsFormula.h"

float TankWeapon::GetMegaTrapperDamage(int level)
{
	return TankStatsFormula::GetBulletDamage(level) * 5.1f;
}

int TankWeapon::GetMegaTrapperPenetration(int level)
{
	// 通常トラップはTank弾の2倍。メガトラップは通常トラップの2.5倍。
	return TankStatsFormula::GetBulletPenetration(level) * 5;
}
