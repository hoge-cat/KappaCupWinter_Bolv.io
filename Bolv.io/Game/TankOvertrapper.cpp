#include "stdafx.h"
#include "TankWeapon.h"
#include "TankStatsFormula.h"

TankWeapon::DroneDeployment TankWeapon::GetOvertrapperDroneDeployment()
{
	return {2, 0.975f, 1.0f, 60.0f / 17.0f};
}

float TankWeapon::GetOvertrapperReloadInterval(int reloadLevel) const
{
	return (60.0f / 66.0f) * GetTrapperReloadInterval(reloadLevel, false) /
	       GetTrapperReloadInterval(0, false);
}

float TankWeapon::GetOvertrapperDamage(int level)
{
	return TankStatsFormula::GetBulletDamage(level) * 2.0f;
}
