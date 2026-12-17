#include "stdafx.h"
#include "TankWeapon.h"
#include "GunnerSettings.h"

TankWeapon::ProjectileModifiers TankWeapon::GetGunnerTrapperProjectileModifiers()
{
	return {GunnerSettings::BULLET_DAMAGE_MULTIPLIER, 1.0f, 1.0f};
}
