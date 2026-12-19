#include "stdafx.h"
#include "TankWeapon.h"
#include "GunnerSettings.h"

TankWeapon::ProjectileModifiers TankWeapon::GetGunnerTrapperProjectileModifiers()
{
	return {GunnerSettings::BULLET_DAMAGE_MULTIPLIER, 1.0f, 1.0f};
}

float TankWeapon::GetGunnerTrapperRearInterval(int reloadLevel)
{
	constexpr int reloadTicks[] = {45, 42, 38, 35, 32, 29, 27, 24};
	return (60.0f / 34.0f) * reloadTicks[reloadLevel] / reloadTicks[0];
}
