#include "stdafx.h"
#include "EnemyWeapon.h"
#include "TankStatsFormula.h"

#include "Enemy.h"
#include "EnemyBullet.h"

#include <cmath>
#include <cstdlib>

namespace
{
	// Player側と合わせたBolv.io調整値
	const float TWIN_BARREL_OFFSET = 11.0f;

	const float SNIPER_MUZZLE_MULTIPLIER = 1.35f;

	const float MACHINE_GUN_SPREAD_DEG = 6.0f;

} // namespace

// Update
void EnemyWeapon::Update(Enemy& enemy, const Vector3& position, const Vector3& direction, bool hasTarget)
{
	const float deltaTime = g_gameTime->GetFrameDeltaTime();
	m_sprayerPattern.Advance(deltaTime);
	const EnemyEvolution::TankClass tankClass = enemy.GetTankClass();
	if (tankClass != EnemyEvolution::Sprayer)
	{
		m_sprayerPattern.Reset();
	}

	// プレイヤーと同様、フレームをまたいだリロードの超過時間を保持する。
	if (m_remainingTime > 0.0f)
	{
		m_remainingTime -= deltaTime;
	}

	// 巡回中もリロードは進めるが、対象のない空撃ちはしない。
	if (!hasTarget)
	{
		m_remainingTime = std::fmax(0.0f, m_remainingTime);
		return;
	}

	if (m_remainingTime > 0.0f && tankClass != EnemyEvolution::Sprayer)
	{
		return;
	}

	Vector3 aimDirection = direction;

	aimDirection.y = 0.0f;

	const float lengthSquared = aimDirection.x * aimDirection.x + aimDirection.z * aimDirection.z;

	if (lengthSquared <= 0.0001f)
	{
		m_remainingTime = std::fmax(0.0f, m_remainingTime);
		return;
	}

	aimDirection.Normalize();

	// Smasher
	if (tankClass == EnemyEvolution::Smasher)
	{
		m_remainingTime = std::fmax(0.0f, m_remainingTime);
		m_twinFireLeft = true;

		return;
	}

	float reloadInterval = enemy.GetReloadInterval();

	// Twin
	// 左右を交互に発射。
	if (tankClass == EnemyEvolution::Twin)
	{
		float sideOffset = TWIN_BARREL_OFFSET;

		if (m_twinFireLeft)
		{
			sideOffset = -TWIN_BARREL_OFFSET;
		}

		Fire(enemy, position, aimDirection, sideOffset);

		m_twinFireLeft = !m_twinFireLeft;

		reloadInterval *= 0.5f;
	}

	// Sniper
	else if (tankClass == EnemyEvolution::Sniper)
	{
		Fire(enemy, position, aimDirection);

		reloadInterval = TankStatsFormula::GetSniperReloadInterval(enemy.GetStats().GetLevel(EnemyStats::Reload));
	}

	// Machine Gun
	else if (tankClass == EnemyEvolution::MachineGun)
	{
		const float random01 = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);

		const float spreadAngle = (random01 * 2.0f - 1.0f) * MACHINE_GUN_SPREAD_DEG;

		Fire(enemy, position, aimDirection, 0.0f, spreadAngle);

		reloadInterval = TankStatsFormula::GetMachineGunReloadInterval(enemy.GetStats().GetLevel(EnemyStats::Reload));

		m_twinFireLeft = true;
	}

	// Flank Guard
	// 本家同様、前後同時発射。
	else if (tankClass == EnemyEvolution::FlankGuard)
	{
		Fire(enemy, position, aimDirection);

		Vector3 backDirection = aimDirection * -1.0f;

		Fire(enemy, position, backDirection);
	}

	// プレイヤーと同じ大小の発射間隔・弾性能を使う。
	else if (tankClass == EnemyEvolution::Sprayer)
	{
		const int reloadLevel = enemy.GetStats().GetLevel(EnemyStats::Reload);
		const SprayerShotPattern::Shots shots = m_sprayerPattern.ConsumeShots(reloadLevel);
		for (int barrel = 0; barrel < 2; ++barrel)
		{
			const bool smallShot = barrel == 1;
			if (smallShot ? !shots.smallShot : !shots.large)
			{
				continue;
			}
			const float random = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
			const float spread = (random * 2.0f - 1.0f) * SprayerShotPattern::GetSpreadDegrees(smallShot);
			const float size = smallShot ? SprayerShotPattern::SMALL_BULLET_SIZE : 1.0f;
			Fire(enemy, position, aimDirection, 0.0f, spread, SprayerShotPattern::GetDamageMultiplier(smallShot), size,
			     SprayerShotPattern::GetMuzzleDistanceMultiplier(smallShot));
		}
		return;
	}

	// Basic
	else
	{
		Fire(enemy, position, aimDirection);

		m_twinFireLeft = true;
	}

	// 安全下限
	if (reloadInterval < 0.04f)
	{
		reloadInterval = 0.04f;
	}

	// 通常の超過分だけを引き継ぎ、長い処理落ちによる連射の蓄積は捨てる。
	// 1フレームに行う射撃処理は従来どおり1回まで。
	m_remainingTime = (m_remainingTime > -reloadInterval) ? m_remainingTime + reloadInterval : reloadInterval;
}

// Fire
void EnemyWeapon::Fire(Enemy& enemy, const Vector3& position, const Vector3& originalDirection, float sideOffset,
                       float spreadAngleDeg, float damageMultiplier, float bulletScaleMultiplier,
                       float muzzleDistanceMultiplier)
{
	Vector3 direction = originalDirection;

	direction.y = 0.0f;

	if (direction.x * direction.x + direction.z * direction.z <= 0.0001f)
	{
		return;
	}

	direction.Normalize();

	const EnemyEvolution::TankClass tankClass = enemy.GetTankClass();

	// 拡散
	if (spreadAngleDeg != 0.0f)
	{
		const float radian = spreadAngleDeg * 3.14159265f / 180.0f;

		const float cosValue = std::cos(radian);

		const float sinValue = std::sin(radian);

		const float originalX = direction.x;

		const float originalZ = direction.z;

		direction.x = originalX * cosValue + originalZ * sinValue;

		direction.z = -originalX * sinValue + originalZ * cosValue;

		direction.Normalize();
	}

	const float levelScale = enemy.GetLevelScale();

	// 右方向
	Vector3 right(direction.z, 0.0f, -direction.x);

	if (right.x * right.x + right.z * right.z > 0.0001f)
	{
		right.Normalize();
	}

	// 発射位置
	Vector3 firePosition = position;

	firePosition.y += 30.0f * levelScale;

	firePosition += right * (sideOffset * levelScale);

	float muzzleDistance = 56.0f;

	if (tankClass == EnemyEvolution::Sniper)
	{
		muzzleDistance *= SNIPER_MUZZLE_MULTIPLIER;
	}

	if (tankClass == EnemyEvolution::MachineGun)
	{
		// プレイヤーと同じ砲身寸法で砲口位置をそろえる。
		muzzleDistance = 56.0f * SprayerShotPattern::GetMuzzleDistanceMultiplier(false);
	}

	firePosition += direction * (muzzleDistance * muzzleDistanceMultiplier * levelScale);

	// 弾性能
	float damage = enemy.GetBulletDamage();

	float speed = enemy.GetBulletSpeed();

	float penetration = enemy.GetBulletPenetration();

	float collisionDamage = enemy.GetBulletCollisionDamage();

	// Sniper
	if (tankClass == EnemyEvolution::Sniper)
	{
		speed *= TankStatsFormula::GetSniperBulletSpeedMultiplier();
	}

	// 小弾などの補正
	// 敵のTwinにもプレイヤーと同じ一発の補正を適用する。
	if (tankClass == EnemyEvolution::Twin)
	{
		damageMultiplier *= 0.65f;
		penetration *= 0.9f;
	}
	else if (tankClass == EnemyEvolution::MachineGun)
	{
		damageMultiplier *= TankStatsFormula::GetMachineGunBulletDamageMultiplier();
	}
	damage *= damageMultiplier;
	collisionDamage *= damageMultiplier;

	// 弾生成
	EnemyBullet* bullet = NewGO<EnemyBullet>(0, "enemyBullet");

	if (bullet == nullptr)
	{
		return;
	}

	bullet->Init(firePosition, direction, damage, speed, penetration, collisionDamage,
	             levelScale * bulletScaleMultiplier, &enemy);
}