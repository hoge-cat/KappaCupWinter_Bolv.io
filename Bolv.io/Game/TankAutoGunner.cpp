#include "stdafx.h"
#include "TankWeapon.h"
#include "TankStatsFormula.h"
#include "GunnerSettings.h"

TankWeapon::ProjectileModifiers TankWeapon::GetAutoGunnerProjectileModifiers()
{
	return {GunnerSettings::AUTO_GUNNER_MAIN_DAMAGE_MULTIPLIER, GunnerSettings::BULLET_PENETRATION_MULTIPLIER, GunnerSettings::BULLET_SPEED_MULTIPLIER};
}

float TankWeapon::GetAutoGunnerTurretDamage(int level)
{
	return TankStatsFormula::GetBulletDamage(level) * GunnerSettings::AUTO_GUNNER_TURRET_DAMAGE_MULTIPLIER;
}
