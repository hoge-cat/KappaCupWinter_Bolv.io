#include "stdafx.h"
#include "EnemyWeapon.h"
#include "EnemyLoadout.h"
#include "TankStatsFormula.h"
#include "TwinEvolution.h"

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
void EnemyWeapon::Update(Enemy& enemy, const Vector3& position, const Vector3& direction, bool hasTarget, bool firePrimary)
{
	const float deltaTime = g_gameTime->GetFrameDeltaTime();
	m_sprayerPattern.Advance(deltaTime);
	UpdateSpecialWeapons(enemy, position, direction, deltaTime, hasTarget);
	const EnemyEvolution::TankClass tankClass = enemy.GetTankClass();
	if (tankClass != PlayerEvolution::Sprayer)
	{
		m_sprayerPattern.Reset();
	}

	// プレイヤーと同様、フレームをまたいだリロードの超過時間を保持する。
	if (m_remainingTime > 0.0f)
	{
		m_remainingTime -= deltaTime;
	}

	// 巡回中もリロードは進めるが、対象のない空撃ちはしない。
	if (!firePrimary || !EnemyLoadout::HasPrimaryGun(tankClass))
	{
		m_remainingTime = std::fmax(0.0f, m_remainingTime);
		return;
	}

	if (m_remainingTime > 0.0f && tankClass != PlayerEvolution::Sprayer)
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
	if (tankClass == PlayerEvolution::Smasher)
	{
		m_remainingTime = std::fmax(0.0f, m_remainingTime);
		m_twinFireLeft = true;

		return;
	}

	float reloadInterval = enemy.GetReloadInterval();

	// 追加機体は表示と同じ砲身を使い、グループごとに発射する。
	if (const auto* pattern = EnemyLoadout::Find(tankClass))
	{
		const bool alternatePairs = tankClass == PlayerEvolution::OctoTank ||
		    tankClass == PlayerEvolution::TripleTwin || tankClass == PlayerEvolution::TwinFlank;
		const bool sequential = tankClass == PlayerEvolution::Triplet || tankClass == PlayerEvolution::Gunner ||
		    tankClass == PlayerEvolution::Hunter || tankClass == PlayerEvolution::Predator ||
		    tankClass == PlayerEvolution::Streamliner || tankClass == PlayerEvolution::AutoGunner ||
		    tankClass == PlayerEvolution::GunnerTrapper;
		for (int i = 0; i < pattern->count; ++i)
		{
			if ((sequential && i != m_patternStep) || (alternatePairs && i % 2 != m_patternStep))
				continue;
			const auto& barrel = pattern->barrels[i];
			const bool propulsion = PlayerEvolution::UsesRearPropulsion(tankClass);
			const float damage = tankClass == PlayerEvolution::SpreadShot ? (i == 0 ? 1.0f : 0.60f)
			    : propulsion && i != 0 ? 0.20f : pattern->damage;
			auto* shot = Fire(enemy, position, aimDirection, barrel.sideOffset, barrel.angle, damage, barrel.bulletSize,
			                  (50.0f * barrel.length + 6.0f * barrel.bulletSize) / 56.0f);
			if (!shot)
				continue;
			if (propulsion)
				enemy.AddKnockback(shot->GetDirection() * -1.0f, i == 0 ? 7.5f : i < 3 ? 52.0f : 39.0f);
			if (tankClass == PlayerEvolution::Skimmer || tankClass == PlayerEvolution::Rocketeer)
			{
				const bool rocket = tankClass == PlayerEvolution::Rocketeer;
				const float interval = (rocket ? 0.36f : 1.0f / 3.0f) * enemy.GetReloadInterval() / 0.6f;
				shot->ConfigureSpecial(rocket ? EnemyBullet::Kind::Rocket : EnemyBullet::Kind::SkimmerShell,
				                       shot->GetCollisionRadius(), 2.90f, interval);
			}
		}
		if (sequential || alternatePairs)
			m_patternStep = (m_patternStep + 1) % (sequential ? pattern->count : 2);
		reloadInterval = EnemyLoadout::Reload(tankClass, m_patternStep, enemy.GetStats().GetLevel(EnemyStats::Reload), reloadInterval);
	}

	// Twin
	// 左右を交互に発射。
	else if (tankClass == PlayerEvolution::Twin)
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
	else if (tankClass == PlayerEvolution::Sniper)
	{
		Fire(enemy, position, aimDirection);

		reloadInterval = TankStatsFormula::GetSniperReloadInterval(enemy.GetStats().GetLevel(EnemyStats::Reload));
	}

	// Machine Gun
	else if (tankClass == PlayerEvolution::MachineGun)
	{
		const float random01 = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);

		const float spreadAngle = (random01 * 2.0f - 1.0f) * MACHINE_GUN_SPREAD_DEG;

		Fire(enemy, position, aimDirection, 0.0f, spreadAngle);

		reloadInterval = TankStatsFormula::GetPlayerMachineGunReloadInterval(enemy.GetStats().GetLevel(EnemyStats::Reload));

		m_twinFireLeft = true;
	}

	// Flank Guard
	// 本家同様、前後同時発射。
	else if (tankClass == PlayerEvolution::FlankGuard)
	{
		Fire(enemy, position, aimDirection);

		Vector3 backDirection = aimDirection * -1.0f;

		Fire(enemy, position, backDirection);
	}

	// プレイヤーと同じ大小の発射間隔・弾性能を使う。
	else if (tankClass == PlayerEvolution::Sprayer)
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
EnemyBullet* EnemyWeapon::Fire(Enemy& enemy, const Vector3& position, const Vector3& originalDirection, float sideOffset,
                       float spreadAngleDeg, float damageMultiplier, float bulletScaleMultiplier,
                       float muzzleDistanceMultiplier)
{
	Vector3 direction = originalDirection;

	direction.y = 0.0f;

	if (direction.x * direction.x + direction.z * direction.z <= 0.0001f)
	{
		return nullptr;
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

	if (tankClass == PlayerEvolution::Sniper)
	{
		muzzleDistance *= SNIPER_MUZZLE_MULTIPLIER;
	}

	if (tankClass == PlayerEvolution::MachineGun)
	{
		// プレイヤーと同じ砲身寸法で砲口位置をそろえる。
		muzzleDistance = 56.0f * SprayerShotPattern::GetMuzzleDistanceMultiplier(false);
	}
	if (tankClass == PlayerEvolution::Skimmer)
	{
		muzzleDistance = 50.0f * TankStatsFormula::SKIMMER_INNER_LENGTH + 6.0f * bulletScaleMultiplier;
		muzzleDistanceMultiplier = 1.0f;
	}
	else if (tankClass == PlayerEvolution::Rocketeer)
	{
		muzzleDistance = TankStatsFormula::ROCKETEER_MUZZLE + 6.0f * bulletScaleMultiplier;
		muzzleDistanceMultiplier = 1.0f;
	}

	firePosition += direction * (muzzleDistance * muzzleDistanceMultiplier * levelScale);

	// 弾性能
	float damage = enemy.GetBulletDamage();

	float speed = enemy.GetBulletSpeed();

	float penetration = enemy.GetBulletPenetration();

	float collisionDamage = enemy.GetBulletCollisionDamage();

	// Sniper
	if (tankClass == PlayerEvolution::Sniper)
	{
		speed *= TankStatsFormula::GetSniperBulletSpeedMultiplier();
	}

	// 小弾などの補正
	// 敵のTwinにもプレイヤーと同じ一発の補正を適用する。
	if (tankClass == PlayerEvolution::Twin)
	{
		damageMultiplier *= 0.585f;
		penetration *= 0.9f;
	}
	else if (tankClass == PlayerEvolution::MachineGun)
	{
		damageMultiplier *= TankStatsFormula::GetMachineGunBulletDamageMultiplier();
	}
	if (const auto* pattern = EnemyLoadout::Find(tankClass))
	{
		penetration *= pattern->penetration;
		speed *= EnemyLoadout::BulletSpeedMultiplier(tankClass);
	}
	damage *= damageMultiplier;
	collisionDamage *= damageMultiplier;

	// 弾生成
	EnemyBullet* bullet = NewGO<EnemyBullet>(0, "enemyBullet");

	if (bullet == nullptr)
	{
		return nullptr;
	}

	bullet->Init(firePosition, direction, damage, speed, penetration, collisionDamage,
	             levelScale * bulletScaleMultiplier, &enemy);
	// プレイヤーと同じ射撃反動を、実際に発射した方向へ適用する。
	float recoil = 0.0f;
	switch (tankClass)
	{
	case PlayerEvolution::Destroyer: case PlayerEvolution::Hybrid:
		recoil = 30.0f * 0.65f * 15.0f;
		break;
	case PlayerEvolution::Annihilator:
		recoil = 30.0f * 0.65f * 15.0f * TankStatsFormula::ANNIHILATOR_RECOIL_MULTIPLIER;
		break;
	case PlayerEvolution::PentaShot: case PlayerEvolution::Triplet: case PlayerEvolution::SpreadShot:
		recoil = 30.0f * TwinEvolution::Find(tankClass)->recoil * bulletScaleMultiplier * bulletScaleMultiplier;
		break;
	default: break;
	}
	if (recoil > 0.0f)
		enemy.AddKnockback(direction * -1.0f, recoil);
	enemy.Reveal();
	return bullet;
}
