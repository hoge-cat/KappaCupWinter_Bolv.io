#include "stdafx.h"
#include "TankWeapon.h"

float TankWeapon::GetMegaTrapperDamage(int level)
{
	return 12.6f + 5.4f * level;
}
