#include "stdafx.h"
#include "TankVisual.h"
#include "TankWeapon.h"
#include "TankStatsFormula.h"
#include "Bullet.h"
#include "Player.h"

void TankVisual::UpdateRocketeer(const Vector3& modelPosition, const Quaternion& forwardRotation, const Vector3& normalBarrelScale)
{
	if (!m_rocketeerBarrel.GetModel().IsInited())
		m_rocketeerBarrel.Init("Assets/modelData/tank/TankRocketeerBarrel.tkm");
	m_rocketeerBarrel.SetPosition(modelPosition);
	m_rocketeerBarrel.SetRotation(forwardRotation);
	m_rocketeerBarrel.SetScale(normalBarrelScale);
	m_rocketeerBarrel.Update();
}

void TankWeapon::ConfigureRocketeerPayload(const Player& player, Bullet& bullet)
{
	const auto& stats = player.GetStats();
	const float interval = 0.36f * stats.GetReloadInterval() / TankStatsFormula::GetReloadInterval(0);
	bullet.ConfigureRocket(stats.GetBulletDamageValue() * 0.18f, stats.GetBulletPenetrationValue(),
	                        stats.GetBulletSpeedValue() * 0.90f, interval);
}

void TankWeapon::FireRocketeer(const Vector3& playerPosition, const Vector3& aimDirection)
{
		Fire(playerPosition, aimDirection, 0.0f, 0.0f, TankStatsFormula::ROCKETEER_BULLET_SCALE);
}

TankWeapon::ProjectileModifiers TankWeapon::GetRocketeerProjectileModifiers()
{
	return {5.0f, 2.2f, 0.62f};
}
