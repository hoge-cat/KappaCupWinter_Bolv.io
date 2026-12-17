#include "stdafx.h"
#include "TankWeapon.h"

float TankWeapon::GetAutoTrapperTurretDamage(int level)
{
	return 3.15f + 1.35f * level;
}
