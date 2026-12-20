#include "stdafx.h"
#include "Enemy.h"
#include "PlayerProgress.h"
#include "BulletImpact.h"
#include "Player.h"
#include "AudioManager.h"

#include <cmath>

// Start
bool Enemy::Start()
{
	m_player = FindGO<Player>("player");

	return true;
}

// Configure
void Enemy::Configure(int level, EnemyEvolution::BuildType buildType)
{
	// Level
	if (level < 1)
	{
		level = 1;
	}

	if (level > 45)
	{
		level = 45;
	}

	m_level = level;
	m_score = PlayerProgress::GetTotalExperienceForLevel(level);

	// Evolution
	m_evolution.Configure(m_level, buildType);

	// Stats
	m_stats.Reset();

	BuildStats();

	// HP
	// 再設定時も、前の被弾や回復の待ち時間を持ち越さない。
	m_health = PlayerHealth();
	m_health.SetMaxHP(m_stats.GetMaxHealthValue(m_level));

	// AI
	switch (m_evolution.GetBuildType())
	{
	case EnemyEvolution::Rammer:

		m_moveType = EnemyMoveType::Chase;

		break;

	case EnemyEvolution::SniperShooter:

		m_moveType = EnemyMoveType::KeepDistance;

		break;

	case EnemyEvolution::RapidShooter:

		m_moveType = EnemyMoveType::KeepDistance;

		break;

	case EnemyEvolution::TwinShooter:

		m_moveType = EnemyMoveType::Orbit;

		break;

	case EnemyEvolution::FlankShooter:

		m_moveType = EnemyMoveType::Orbit;

		break;

	case EnemyEvolution::Balanced:

	default:

		m_moveType = EnemyMoveType::KeepDistance;

		break;
	}
}

// Upgrade Point Count
int Enemy::CalculateUpgradePointCount() const
{
	int points = 0;

	// Lv2～28
	for (int level = 2; level <= m_level && level <= 28; ++level)
	{
		++points;
	}

	// Lv30 / 33 / 36 / 39 / 42 / 45
	for (int level = 30; level <= m_level && level <= 45; level += 3)
	{
		++points;
	}

	return points;
}

float Enemy::GetLevelScale() const
{
	return std::pow(1.01f, static_cast<float>(m_level - 1));
}

// Update
void Enemy::Update()
{
	if (IsDead())
	{
		return;
	}

	const float deltaTime = g_gameTime->GetFrameDeltaTime();

	// 回復してから退避・戦闘復帰を判断する。ポーズ中はUpdate自体が止まる。
	m_health.UpdateRegeneration(deltaTime, m_stats.GetHealthRegenPerSecond(m_health.GetMaxHP()));

	// ターゲット選択
	m_targeting.Update(*this, m_player, deltaTime);

	// 移動
	const Vector3 previousPosition = m_position;
	Move();
	const Vector3 travel = m_position - previousPosition;
	if (PlayerEvolution::CanCloak(GetTankClass()) && travel.x * travel.x + travel.z * travel.z <= 4.0f * deltaTime * deltaTime)
		m_cloakTime += deltaTime;
	else
		Reveal();

	// Contact
	// Player
	// Enemy
	// Shape
	// すべてEnemyContact側で処理。
	m_contact.Update(*this, m_position, m_player);

	if (IsDead())
	{
		return;
	}

	// Smasherは射撃しない
	if (PlayerEvolution::HasRamOnlyUpgrades(GetTankClass()))
	{
		return;
	}

	// Chase型は射撃しない
	if (m_moveType == EnemyMoveType::Chase && GetTankClass() == PlayerEvolution::Basic)
	{
		return;
	}

	// 射撃
	m_weapon.Update(*this, m_position, m_direction, m_targeting.HasTarget());
}

// Move
void Enemy::Move()
{
	// Movement Speed
	const float movementSpeedMultiplier = m_stats.GetMovementSpeedMultiplier(m_level);

	// 基本照準精度
	// Lvが高いほど正確。
	float maxAimErrorDeg = 10.0f - static_cast<float>(m_level - 1) * (8.0f / 44.0f);

	if (maxAimErrorDeg < 2.0f)
	{
		maxAimErrorDeg = 2.0f;
	}

	// 照準ズレ変更周期
	float aimChangeInterval = 0.65f;

	const EnemyEvolution::TankClass tankClass = m_evolution.GetTankClass();

	// Sniper
	if (tankClass == PlayerEvolution::Sniper)
	{
		maxAimErrorDeg *= 0.55f;

		aimChangeInterval = 0.85f;
	}

	// Machine Gun
	else if (tankClass == PlayerEvolution::MachineGun)
	{
		maxAimErrorDeg *= 1.20f;

		aimChangeInterval = 0.55f;
	}

	// Flank Guard
	else if (tankClass == PlayerEvolution::FlankGuard)
	{
		maxAimErrorDeg *= 1.15f;

		aimChangeInterval = 0.60f;
	}

	// Sprayer
	else if (tankClass == PlayerEvolution::Sprayer)
	{
		maxAimErrorDeg *= 1.25f;

		aimChangeInterval = 0.50f;
	}

	// Twin
	else if (tankClass == PlayerEvolution::Twin)
	{
		maxAimErrorDeg *= 1.05f;

		aimChangeInterval = 0.60f;
	}

	// Smasher
	else if (tankClass == PlayerEvolution::Smasher)
	{
		maxAimErrorDeg = 0.0f;

		aimChangeInterval = 1.0f;
	}

	// Movement更新
	// 重要：
	// Player固定ではなく、
	// EnemyTargetingが選んだ相手へ向かう。
	const EnemyMoveType moveType = !m_targeting.HasTarget() || m_targeting.IsRetreating() ||
	                                       m_targeting.IsTargetProjectile() || m_targeting.IsDodging()
	                                   ? EnemyMoveType::Travel
	                                   : m_moveType;
	const auto targetOffset = m_targeting.GetTargetPosition() - m_position;
	const float targetDistanceSquared = targetOffset.x * targetOffset.x + targetOffset.z * targetOffset.z;
	const bool ambush = PlayerEvolution::CanCloak(tankClass) &&
	    !m_targeting.IsRetreating() && !m_targeting.IsDodging() &&
	    (!m_targeting.HasTarget() || (tankClass == PlayerEvolution::Landmine && targetDistanceSquared > 320.0f * 320.0f));
	const Vector3 movementTarget = ambush ? m_position : m_targeting.GetMovementPosition();
	m_movement.Update(m_position, m_direction, movementTarget, moveType,
	                  g_gameTime->GetFrameDeltaTime(), movementSpeedMultiplier, maxAimErrorDeg, aimChangeInterval,
	                  m_targeting.GetTargetPosition());
}

// Render
void Enemy::Render(RenderContext& rc)
{
	(void)rc;
}

int Enemy::GetExperienceReward() const
{
	return PlayerProgress::GetTankKillReward(m_score);
}

// TakeDamage
void Enemy::TakeDamage(float damage, bool rewardPlayer)
{
	if (damage <= 0 || IsDead())
	{
		return;
	}

	if (damage > 0.0f)
		Reveal();
	m_health.TakeDamage(damage);
	if (!m_health.IsDead())
	{
		return;
	}
	BulletImpact::EmitDestruction(m_position + Vector3(0, 30 * GetLevelScale(), 0), GetLevelScale(),
	                              Vector4(0.95f, 0.30f, 0.34f, 1));

	// 撃破確定時に一度だけSEを再生する。
	// SoundSourceはワンショット再生終了後に自動削除される。
	if (auto* audio = FindGO<AudioManager>("audioManager"))
	{
		audio->PlayDestroySE();
	}

	if (m_player != nullptr && rewardPlayer)
	{
		m_player->AddExperience(GetExperienceReward());
	}
}

// IsHit
bool Enemy::IsHit(const Vector3& start, const Vector3& end, float bulletRadius) const
{
	if (IsDead())
	{
		return false;
	}

	Vector3 center = m_position;

	center.y += 30.0f * GetLevelScale();

	const Vector3 movement = end - start;

	const Vector3 toCenter = center - start;

	const float lengthSquared = movement.x * movement.x + movement.y * movement.y + movement.z * movement.z;

	float t = 0.0f;

	if (lengthSquared > 0.0001f)
	{
		t = (toCenter.x * movement.x + toCenter.y * movement.y + toCenter.z * movement.z) / lengthSquared;

		if (t < 0.0f)
		{
			t = 0.0f;
		}

		if (t > 1.0f)
		{
			t = 1.0f;
		}
	}

	const Vector3 closest = start + movement * t;

	const Vector3 difference = center - closest;

	const float distanceSquared =
	    difference.x * difference.x + difference.y * difference.y + difference.z * difference.z;

	const float hitRadius = GetCollisionRadius() + bulletRadius;

	return distanceSquared <= hitRadius * hitRadius;
}
