#include "stdafx.h"
#include "TankWeapon.h"
#include "TankStatsFormula.h"

TankWeapon::DroneDeployment TankWeapon::GetOvertrapperDroneDeployment()
{
	return {2, 0.975f, 1.0f, 0.0f};
}

float TankWeapon::GetOvertrapperDamage(int level)
{
	return TankStatsFormula::GetBulletDamage(level) * 2.0f;
}
