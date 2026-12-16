#include "stdafx.h"
#include "ArenaBounds.h"
#include "TrapperSettings.h"
#include "TankStatsFormula.h"
#include "Player.h"
#include "DefenderBoss.h"

#include "Bullet.h"
#include "BulletImpact.h"

#include "ShapeBox.h"
#include "Enemy.h"
#include "EnemyBullet.h"
#include "CollisionGrid.h"
#include "AudioManager.h"

#include <chrono>
#include <cstdlib>

namespace
{
	// 同時に大量の弾が命中してもSEが重なりすぎないようにする。
	// SoundSourceはワンショット再生後に自動削除されるため保持しない。
	void PlayCollisionDamageSE()
	{
		using Clock = std::chrono::steady_clock;
		static Clock::time_point lastPlayed;
		const auto now = Clock::now();

		if (lastPlayed != Clock::time_point{} && now - lastPlayed < std::chrono::milliseconds(80))
		{
			return;
		}

		AudioManager* audio = FindGO<AudioManager>("audioManager");
		if (audio == nullptr)
		{
			return;
		}

		lastPlayed = now;
		audio->PlayDamageSE();
	}

	// CollisionGrid検索時の余裕
	// 弾の移動線分の周囲64まで検索する。
	// Enemy / Shape / EnemyBulletの
	// 当たり判定サイズを十分含められる値。
	const float COLLISION_QUERY_MARGIN = 64.0f;

	// ShapeのBody Damageを
	// Bullet Penetration内部値へ変換する倍率。
	// 現在のSquare調整用。
	// Square:
	// Body Damage = 8
	// 8 × 25
	// = 200
	// 無強化Bullet Penetrationも200なので、
	// 無強化弾はSquareへ1回接触すると消滅する。
	// ※これはBolv.io側でSquareの耐久感を
	// 本家風に合わせるための内部スケール。
	const int SHAPE_BODY_DAMAGE_TO_PENETRATION_SCALE = 25;

	// TankのBody Damageを
	// Bullet Penetration内部値へ変換する倍率。
	// Body Damage 0:
	// ProjectileへのDamage = 5
	// Bolv.ioのBullet Penetration:
	// 200, 350, 500...
	// 100倍スケールなので
	// Tank側も100倍して比較する。
	const int TANK_BODY_DAMAGE_TO_PENETRATION_SCALE = 100;
} // namespace

// Init
void Bullet::Init(const Vector3& position, const Vector3& direction, float damage, float speed, float penetration,
                  float collisionDamage, float levelScale)
{
	// Position
	m_position = position;

	// Direction
	m_direction = direction;

	const float directionLengthSquared =
	    m_direction.x * m_direction.x + m_direction.y * m_direction.y + m_direction.z * m_direction.z;

	if (directionLengthSquared > 0.0001f)
	{
		m_direction.Normalize();
	}

	// Damage
	m_damage = damage;

	// Speed
	m_speed = speed;

	// Penetration
	// BulletそのもののHP。
	m_penetration = penetration;

	// Bullet Collision Damage
	m_collisionDamage = collisionDamage;

	// Level Scale
	m_levelScale = levelScale;

	m_radius = 6.0f * m_levelScale;

	// Life Time
	m_remainingTime = LIFETIME;
}

void Bullet::ConfigureDrone(int slot, const Vector3& destination, bool overseer, bool square)
{
	m_droneSlot = slot;
	m_overseerDrone = overseer;
	m_squareDrone = square;
	m_droneDestination = destination;
	m_radius = m_levelScale * (square ? 21.2132f
	                               : 40.0f * TrapperSettings::DRONE_MODEL_SCALE);
	m_droneVelocity = m_direction * (m_speed * 0.28f);
	const float limit = ArenaBounds::HALF_SIZE - m_radius - 2.0f;
	m_position.x = std::fmax(-limit, std::fmin(limit, m_position.x));
	m_position.z = std::fmax(-limit, std::fmin(limit, m_position.z));
}

void Bullet::ConfigureSkimmerShell(float damage, float health, float speed, float interval, bool reverse)
{
	m_remainingTime = 2.90f;
	m_payloadShotDamage = damage;
	m_payloadShotHealth = health;
	m_payloadShotSpeed = speed;
	m_payloadShotInterval = interval;
	m_payloadShotCooldown = interval;
	m_skimmerAngle = std::atan2(m_direction.z, -m_direction.x) * 57.2957795f;
	m_skimmerSpin = reverse ? -240.0f : 240.0f;
}

void Bullet::ConfigureRocket(float damage, float health, float speed, float interval)
{
	m_remainingTime = 2.90f;
	m_payloadShotDamage = damage;
	m_payloadShotHealth = health;
	m_payloadShotSpeed = speed;
	m_payloadShotInterval = interval;
	m_payloadShotCooldown = 0.30f;
	m_rocketLaunchSpeed = m_speed;
}

void Bullet::UpdatePayloadShooting(float deltaTime)
{
	m_skimmerAngle = std::fmod(m_skimmerAngle + m_skimmerSpin * deltaTime, 360.0f);
	m_payloadShotCooldown -= deltaTime;
	if (m_payloadShotCooldown > 0.0f)
		return;
	m_payloadShotCooldown = m_payloadShotCooldown > -m_payloadShotInterval
	    ? m_payloadShotInterval + m_payloadShotCooldown : m_payloadShotInterval;
	constexpr float degreesToRadians = 0.01745329252f;
	const float radians = m_skimmerAngle * degreesToRadians;
	const bool rocket = IsRocket();
	const Vector3 facing = rocket ? m_direction * -1.0f : Vector3(std::sin(radians), 0.0f, std::cos(radians));
	if (rocket)
		m_speed = std::fmin(m_rocketLaunchSpeed * 1.9f, m_speed + m_rocketLaunchSpeed * 0.18f);
	const float scale = m_levelScale * (0.70f / (rocket ? TankStatsFormula::ROCKETEER_BULLET_SCALE
	                                                       : TankStatsFormula::SKIMMER_BULLET_SCALE));
	const float tip = rocket ? TankStatsFormula::ROCKETEER_NOZZLE_TIP
	                         : 50.0f * TankStatsFormula::SKIMMER_PROJECTILE_BARREL_LENGTH;
	const float muzzle = tip * m_levelScale + 6.0f * scale;
	for (int i = 0; i < (rocket ? 1 : 2); ++i)
	{
		Vector3 direction = facing * (i == 0 ? 1.0f : -1.0f);
		Vector3 origin = m_position + direction * muzzle;
		if (ArenaBounds::ClipProjectile(m_position, origin, 6.0f * scale))
			continue;
		if (rocket)
		{
			const float random = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
			const float spread = (random * 2.0f - 1.0f) * 6.0f * degreesToRadians;
			const Vector3 right(direction.z, 0.0f, -direction.x);
			direction = direction * std::cos(spread) + right * std::sin(spread);
		}
		if (auto* child = NewGO<Bullet>(0, "bullet"))
		{
			child->Init(origin, direction, m_payloadShotDamage, m_payloadShotSpeed, m_payloadShotHealth,
			            m_payloadShotDamage * 25.0f, scale);
			child->m_remainingTime = 1.40f;
		}
	}
}


void Bullet::ConfigureFactoryDrone(int slot, float shotDamage, float shotHealth, float shotSpeed, float shotInterval)
{
	ConfigureDrone(slot, m_position, true);
	m_factoryDrone = true;
	m_factoryFacing = m_direction;
	m_radius = 30.0f * TrapperSettings::FACTORY_DRONE_SCALE * m_levelScale;
	m_factoryShotDamage = shotDamage;
	m_factoryShotHealth = shotHealth;
	m_factoryShotSpeed = shotSpeed;
	m_factoryShotInterval = shotInterval;
}

void Bullet::UpdateFactoryShooting(float deltaTime)
{
	m_factoryShotCooldown = std::fmax(0.0f, m_factoryShotCooldown - deltaTime);
	if (m_factoryAim.LengthSq() < 0.0001f)
	{
		m_factoryFacing = m_direction;
		return;
	}
	m_factoryFacing = m_factoryAim;
	m_factoryFacing.Normalize();
	if (m_factoryShotCooldown > 0.0f)
		return;
	if (auto* shot = NewGO<Bullet>(0, "bullet"))
	{
		const float shotScale = m_levelScale * 0.45f;
		const Vector3 muzzle = m_position + m_factoryFacing * (m_radius + shotScale * 7.0f);
		shot->Init(muzzle, m_factoryFacing, m_factoryShotDamage, m_factoryShotSpeed, m_factoryShotHealth,
		           m_factoryShotDamage * 25.0f, shotScale);
		m_factoryShotCooldown = m_factoryShotInterval;
	}
}

void Bullet::ConfigureBattleshipDrone(int spawner, const Vector3& destination)
{
	ConfigureDrone(spawner, destination, true);
	m_battleshipDrone = true;
	m_radius = 40.0f * TrapperSettings::BATTLESHIP_DRONE_SCALE * m_levelScale;
	m_remainingTime = 4.0f;
	m_droneVelocity = m_direction * m_speed;
}

bool Bullet::TryConvertSquare(const ShapeBox& shape)
{
	const auto* player = FindGO<Player>("player");
	if (!player || player->GetHealth().IsDead() ||
	    player->GetEvolution().GetCurrentClass() != PlayerEvolution::Necromancer)
		return false;

	const auto& stats = player->GetStats();
	const int limit = TrapperSettings::GetNecromancerDroneLimit(stats.GetLevel(PlayerStats::Reload));
	bool occupied[TrapperSettings::NECROMANCER_MAX_DRONES] = {};
	QueryGOs<Bullet>("bullet", [&](Bullet* drone)
	{
		if (drone && drone->IsSquareDrone() && !drone->IsDead())
			occupied[drone->GetDroneSlot()] = true;
		return true;
	});
	for (int slot = 0; slot < limit; ++slot)
	{
		if (occupied[slot])
			continue;
		auto* drone = NewGO<Bullet>(0, "bullet");
		if (!drone)
			return false;

		const float scale = shape.GetRenderScale();
		const Vector3 origin = shape.GetCenter();
		Vector3 facing = origin - shape.GetRenderPosition();
		facing.y = 0.0f;
		facing.Normalize();
		const float damage = TankStatsFormula::GetBulletDamage(stats.GetLevel(PlayerStats::BulletDamage)) * 0.838f;
		// Public references differ by version. Keep square drones slightly weaker in Bolv.io.
		const float health = 0.85f * (400.0f + 300.0f * stats.GetLevel(PlayerStats::BulletPenetration));
		drone->Init(origin, facing, damage, stats.GetBulletSpeedValue() * 0.8f, health, damage * 100.0f, scale);
		drone->ConfigureDrone(slot, origin, true, true);
		return true;
	}
	return false;
}

// Start
bool Bullet::Start()
{
	return true;
}

// Update
void Bullet::Update()
{
	const float deltaTime = g_gameTime->GetFrameDeltaTime();

	if (IsDrone())
	{
		const auto* player = FindGO<Player>("player");
		const auto tankClass = player ? player->GetEvolution().GetCurrentClass() : PlayerEvolution::Basic;
		const bool canControlDrone = m_overseerDrone ? PlayerEvolution::UsesManualDrones(tankClass)
		                                            : (tankClass == PlayerEvolution::Overtrapper || tankClass == PlayerEvolution::Hybrid);
		if (!player || player->GetHealth().IsDead() || !canControlDrone ||
		    m_squareDrone != (tankClass == PlayerEvolution::Necromancer) ||
		    m_battleshipDrone != (tankClass == PlayerEvolution::Battleship) ||
		    m_factoryDrone != (tankClass == PlayerEvolution::Factory))
		{
			DeleteGO(this);
			return;
		}
		if (m_factoryDrone)
			UpdateFactoryShooting(deltaTime);
		m_droneImpactCooldown = std::fmax(0.0f, m_droneImpactCooldown - deltaTime);
		const float limit = ArenaBounds::HALF_SIZE - m_radius - 2.0f;
		const Vector3 target(std::fmax(-limit, std::fmin(limit, m_droneDestination.x)), m_position.y,
		                     std::fmax(-limit, std::fmin(limit, m_droneDestination.z)));
		const Vector3 offset = target - m_position;
		const float distance = offset.Length();
		Vector3 desiredVelocity = distance > 0.01f
		    ? offset * std::fmin(2.5f, m_speed / distance)
		    : Vector3::Zero;
		// Keep a visible gap even when several drones share an attack target.
		Vector3 separation = Vector3::Zero;
		QueryGOs<Bullet>("bullet", [&](Bullet* other)
		{
			if (!other || other == this || !other->IsDrone() || other->IsDead() ||
			    other->IsOverseerDrone() != IsOverseerDrone() ||
			    other->IsBattleshipDrone() != IsBattleshipDrone() || other->IsFactoryDrone() != IsFactoryDrone())
				return true;

			Vector3 away = m_position - other->GetPosition();
			away.y = 0.0f;
			const float gap = away.Length();
			const float clearance = (m_radius + other->GetCollisionRadius()) * 1.25f;
			if (gap < clearance)
			{
				const Vector3 direction = gap > 0.001f ? away * (1.0f / gap)
				    : Vector3::AxisX * (m_droneSlot < other->GetDroneSlot() ? -1.0f : 1.0f);
				separation += direction * ((clearance - gap) / clearance);
			}
			return true;
		});
		desiredVelocity += separation * (m_speed * 2.0f);
		const float desiredSpeed = desiredVelocity.Length();
		if (desiredSpeed > m_speed)
			desiredVelocity *= m_speed / desiredSpeed;
		m_droneVelocity += (desiredVelocity - m_droneVelocity) * (1.0f - std::exp(-5.5f * deltaTime));

		const float speedSquared = m_droneVelocity.LengthSq();
		if (speedSquared > 4.0f)
		{
			const float yaw = std::atan2(m_direction.x, m_direction.z);
			const float targetYaw = std::atan2(m_droneVelocity.x, m_droneVelocity.z);
			const float difference = std::remainder(targetYaw - yaw, 6.28318531f);
			const float maxTurn = 5.0f * deltaTime;
			const float nextYaw = yaw + std::fmax(-maxTurn, std::fmin(maxTurn, difference));
			m_direction = Vector3(std::sin(nextYaw), 0.0f, std::cos(nextYaw));
		}
	}
	if (!IsDrone() || m_battleshipDrone)
		m_remainingTime -= deltaTime;

	if (m_remainingTime <= 0.0f)
	{
		DeleteGO(this);

		return;
	}

	// Penetrationが0なら消滅
	if (m_penetration <= 0)
	{
		DeleteGO(this);

		return;
	}

	// 移動前後位置
	const Vector3 previousPosition = m_position;

	Vector3 nextPosition = m_position + GetVelocity() * deltaTime;
	if (IsDrone())
	{
		const float limit = ArenaBounds::HALF_SIZE - m_radius - 2.0f;
		nextPosition.x = std::fmax(-limit, std::fmin(limit, nextPosition.x));
		nextPosition.z = std::fmax(-limit, std::fmin(limit, nextPosition.z));
		if (std::fabs(nextPosition.x) >= limit && nextPosition.x * m_droneVelocity.x > 0.0f)
			m_droneVelocity.x = 0.0f;
		if (std::fabs(nextPosition.z) >= limit && nextPosition.z * m_droneVelocity.z > 0.0f)
			m_droneVelocity.z = 0.0f;
	}
	const bool hitStage = ArenaBounds::ClipProjectile(previousPosition, nextPosition, m_radius);

	// Enemy Bullet
	bool destroyedByEnemyBullet = false;

	// EnemyBullet判定処理
	// CollisionGridでもQueryGOsでも
	// 同じ処理を使えるようLambda化。
	auto enemyBulletCheck = [&](EnemyBullet* enemyBullet)
	{
		// 無効
		if (enemyBullet == nullptr)
		{
			return true;
		}

		if (enemyBullet->IsDead())
		{
			return true;
		}

		// Hit
		if (!enemyBullet->IsHitByBullet(previousPosition, nextPosition, m_radius))
		{
			return true;
		}

		// Enemy BulletへDamage
		BulletImpact::AtHit(previousPosition, nextPosition, m_levelScale, false, [&](const Vector3& end)
		                    { return enemyBullet->IsHitByBullet(previousPosition, end, m_radius); });
		enemyBullet->TakeCollisionDamage(m_collisionDamage);

		// Enemy BulletからこちらもDamage
		m_penetration -= enemyBullet->GetCollisionDamage();

		// Bullet HP消滅
		if (m_penetration <= 0)
		{
			destroyedByEnemyBullet = true;

			return false;
		}

		return true;
	};

	// CollisionGridがある場合
	// 近くのEnemyBulletだけ検索。
	if (g_collisionGrid != nullptr)
	{
		g_collisionGrid->QueryEnemyBullets(previousPosition, nextPosition, COLLISION_QUERY_MARGIN, enemyBulletCheck);
	}
	else
	{
		// CollisionGridがない場合の保険
		QueryGOs<EnemyBullet>("enemyBullet", enemyBulletCheck);
	}

	if (destroyedByEnemyBullet)
	{
		DeleteGO(this);

		return;
	}

	// 防御弾との相殺を先に処理し、トラップ越しの直接ダメージを防ぐ。
	if (m_droneImpactCooldown <= 0.0f &&
	    DefenderBoss::HitByProjectile(previousPosition, nextPosition, m_radius, m_damage, m_penetration))
	{
		if (IsDrone())
			m_droneImpactCooldown = 0.12f;
		if (m_penetration <= 0)
		{
			DeleteGO(this);
			return;
		}
	}

	// Enemy Tank
	// Diep.io風:
	// Bullet Penetration
	// = BulletそのもののHP
	// TankのBody Damageによって
	// Bullet HPも減少する。
	// Bullet HPが相手Tankの
	// Body Damageより少ない場合は、
	// 残っているHP割合に応じて
	// 実際のBullet Damageも低下する。
	bool destroyedByEnemy = false;

	auto enemyCheck = [&](Enemy* enemy)
	{
		// 無効Enemy
		if (enemy == nullptr || m_droneImpactCooldown > 0.0f)
		{
			return true;
		}

		if (enemy->IsDead())
		{
			return true;
		}

		// Hit
		if (!enemy->IsHit(previousPosition, nextPosition, m_radius))
		{
			return true;
		}

		// Enemy Tankの
		// Projectileに対するBody Damage
		const int enemyBodyDamage = enemy->GetBodyDamageVsProjectile();

		// Bullet HPスケールへ変換
		// Body Damage 0:
		// 5 × 100
		// = 500
		const int penetrationDamage = enemyBodyDamage * TANK_BODY_DAMAGE_TO_PENETRATION_SCALE;

		// 実際に与えるDamage
		float actualDamage = m_damage;

		// Bullet HPが
		// Tank Body Damageより少ない場合
		// 残っているBullet HPの割合だけ
		// Damageも低下。
		if (m_penetration < penetrationDamage)
		{
			const float damageRate = static_cast<float>(m_penetration) / static_cast<float>(penetrationDamage);

			actualDamage = m_damage * damageRate;
		}

		// EnemyへDamage
		BulletImpact::AtHit(previousPosition, nextPosition, m_levelScale, false,
		                    [&](const Vector3& end) { return enemy->IsHit(previousPosition, end, m_radius); });
		enemy->TakeDamage(actualDamage);

		// 命中時のダメージSE（連続再生は共通で制限）
		PlayCollisionDamageSE();
		if (IsDrone())
			m_droneImpactCooldown = 0.12f;

		// Tank Body Damageによって
		// Bullet HP減少
		m_penetration -= penetrationDamage;

		// Bullet HPがなくなった
		if (m_penetration <= 0)
		{
			destroyedByEnemy = true;

			return false;
		}

		// Bullet HPが残っている
		// 高Penetration Bulletなら
		// Tankとの接触後も残る。
		return true;
	};

	// CollisionGridで近くのEnemyのみ検索
	if (g_collisionGrid != nullptr)
	{
		g_collisionGrid->QueryEnemies(previousPosition, nextPosition, COLLISION_QUERY_MARGIN, enemyCheck);
	}
	else
	{
		QueryGOs<Enemy>("enemy", enemyCheck);
	}

	if (destroyedByEnemy)
	{
		DeleteGO(this);

		return;
	}

	// Shape
	bool destroyedByShape = false;

	auto shapeCheck = [&](ShapeBox* shapeBox)
	{
		// 無効Shape
		if (shapeBox == nullptr || m_droneImpactCooldown > 0.0f)
		{
			return true;
		}

		if (!shapeBox->IsAlive())
		{
			return true;
		}

		// Hit
		if (!shapeBox->IsHit(previousPosition, nextPosition, m_radius))
		{
			return true;
		}

		if (IsSquareDrone() && shapeBox->TryConvertToDrone())
		{
			m_droneImpactCooldown = 0.12f;
			return false;
		}

		// Shape Body Damage
		const int shapeBodyDamage = shapeBox->GetBodyDamage();

		// Shape Body Damageを
		// Bullet Penetration内部値へ変換
		const int penetrationDamage = shapeBodyDamage * SHAPE_BODY_DAMAGE_TO_PENETRATION_SCALE;

		// 本家風
		// Bullet HPがShape Damageより
		// 少ない場合、
		// 残っているBullet HPの割合だけ
		// Damageを減らす。
		// 現在のSquare:
		// HP = 10
		// Body Damage = 8
		// 無強化Bullet:
		// Damage = 7
		// Penetration = 200
		// 8 × 25 = 200
		// 1回の接触でBulletは消滅。
		float actualDamage = m_damage;

		if (m_penetration < penetrationDamage)
		{
			const float damageRate = static_cast<float>(m_penetration) / static_cast<float>(penetrationDamage);

			actualDamage = m_damage * damageRate;
		}

		// ShapeへDamage
		BulletImpact::AtHit(previousPosition, nextPosition, m_levelScale, false,
		                    [&](const Vector3& end) { return shapeBox->IsHit(previousPosition, end, m_radius); });
		shapeBox->AddImpulse(nextPosition - previousPosition, 38.0f);
		shapeBox->TakeDamage(actualDamage);

		// 命中時のダメージSE（連続再生は共通で制限）
		PlayCollisionDamageSE();
		if (IsDrone())
			m_droneImpactCooldown = 0.12f;

		// Bullet HP減少
		m_penetration -= penetrationDamage;

		// Penetrationがなくなった
		if (m_penetration <= 0)
		{
			destroyedByShape = true;

			return false;
		}

		// Bullet HPが残っていれば
		// そのまま存在する。
		return true;
	};

	// CollisionGridで近くのShapeだけ検索
	if (g_collisionGrid != nullptr)
	{
		g_collisionGrid->QueryShapes(previousPosition, nextPosition, COLLISION_QUERY_MARGIN, shapeCheck);
	}
	else
	{
		QueryGOs<ShapeBox>("shapeBox", shapeCheck);
	}

	if (destroyedByShape)
	{
		DeleteGO(this);

		return;
	}

	if (hitStage)
	{
		BulletImpact::Emit(nextPosition, m_levelScale, false);
		DeleteGO(this);
		return;
	}

	// 移動確定
	m_position = nextPosition;
	if (HasPayload() && !IsDead())
		UpdatePayloadShooting(deltaTime);
}

// Render
void Bullet::Render(RenderContext& rc)
{
	// BulletRenderer側で
	// インスタンシング描画するため、
	// 個別描画はしない。

	(void)rc;
}
