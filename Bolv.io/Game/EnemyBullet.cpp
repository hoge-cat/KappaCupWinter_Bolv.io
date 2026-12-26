#include "stdafx.h"
#include "ArenaBounds.h"
#include "EnemyBullet.h"
#include "BulletImpact.h"

#include "Player.h"
#include "Enemy.h"
#include "ShapeBox.h"
#include "CollisionGrid.h"
#include <cmath>
#include <functional>

namespace
{
	// CollisionGrid検索時の余裕
	const float COLLISION_QUERY_MARGIN = 64.0f;

	// Tank Body Damage
	// ↓
	// Bullet Penetration内部値
	const int TANK_BODY_DAMAGE_TO_PENETRATION_SCALE = 100;

	// Shape Body Damage
	// ↓
	// Bullet Penetration内部値
	const int SHAPE_BODY_DAMAGE_TO_PENETRATION_SCALE = 25;
} // namespace

void EnemyBullet::GiveOwnerScore(int amount)
{
	if (!m_owner || amount <= 0)
		return;
	// 弾が残ったまま発射元が消える場合があるため、生存一覧から探し直す。
	QueryGOs<Enemy>("enemy",
	                [&](Enemy* enemy)
	                {
		                if (!enemy || enemy != m_owner || enemy->IsDead())
			                return true;
		                enemy->AddScore(amount);
		                return false;
	                });
}

// Init
void EnemyBullet::Init(const Vector3& position, const Vector3& direction, float damage, float speed, float penetration,
                       float collisionDamage, float levelScale, Enemy* owner)
{
	// Position
	m_position = position;

	// Owner
	m_owner = owner;

	// Direction
	m_direction = direction;

	m_direction.y = 0.0f;

	const float directionLengthSquared = m_direction.x * m_direction.x + m_direction.z * m_direction.z;

	if (directionLengthSquared > 0.0001f)
	{
		m_direction.Normalize();
	}

	// Damage
	m_damage = damage;

	// Speed
	m_speed = speed;

	// Penetration
	// Bullet自身のHP
	m_bulletHealth = penetration;

	// Bullet Collision Damage
	m_collisionDamage = collisionDamage;

	// Size
	if (levelScale < 0.1f)
	{
		levelScale = 0.1f;
	}

	m_levelScale = levelScale;

	m_radius = 6.0f * m_levelScale;

	// Life Time
	m_remainingTime = 3.0f;
}

// Start
bool EnemyBullet::Start()
{
	return true;
}

// Update
void EnemyBullet::Update()
{
	// Bullet HP
	if (IsDead())
	{
		DeleteGO(this);

		return;
	}

	const float deltaTime = g_gameTime->GetFrameDeltaTime();
	m_shapeContactCooldown -= deltaTime;

	// Life Time
	m_remainingTime -= deltaTime;

	if (m_remainingTime <= 0.0f)
	{
		DeleteGO(this);

		return;
	}

	// 移動前後位置
	// トラップは飛び出した後で減速する。弱めの減速でボスの外周まで届かせる。
	if (m_bossTrap)
	{
		m_speed *= std::exp(-0.9f * deltaTime);
	}
	UpdateSpecial(deltaTime);

	const Vector3 previousPosition = m_position;

	Vector3 nextPosition = m_position + GetVelocity() * deltaTime;
	if (m_kind == Kind::FactoryDrone)
	{
		const float limit = ArenaBounds::HALF_SIZE - m_radius - 2.0f;
		nextPosition.x = std::fmax(-limit, std::fmin(limit, nextPosition.x));
		nextPosition.z = std::fmax(-limit, std::fmin(limit, nextPosition.z));
		if (std::fabs(nextPosition.x) >= limit && nextPosition.x * m_factoryVelocity.x > 0.0f)
			m_factoryVelocity.x = 0.0f;
		if (std::fabs(nextPosition.z) >= limit && nextPosition.z * m_factoryVelocity.z > 0.0f)
			m_factoryVelocity.z = 0.0f;
	}
	const bool hitStage = ArenaBounds::ClipProjectile(previousPosition, nextPosition, m_radius);

	// 違う戦車が発射した弾同士も相殺し、敵AIの迎撃を実際の衝突へつなげる。
	// 同じ組を両方のUpdateで処理しない。発射した本人の弾同士は無視する。
	QueryGOs<EnemyBullet>("enemyBullet",
	                      [&](EnemyBullet* other)
	                      {
		                      if (!other || other == this || other->IsDead() || other->GetOwner() == m_owner ||
		                          std::less<const EnemyBullet*>{}(other, this))
			                      return true;
		                      if (!other->IsHitByBullet(previousPosition, nextPosition, m_radius))
			                      return true;
		                      const float otherDamage = other->GetCollisionDamage();
		                      other->TakeCollisionDamage(m_collisionDamage);
		                      m_bulletHealth -= otherDamage;
		                      return m_bulletHealth > 0;
	                      });
	if (IsDead())
	{
		DeleteGO(this);
		return;
	}

	// Player
	Player* player = FindGO<Player>("player");

	if (player != nullptr && !player->GetHealth().IsDead() &&
	    IsHitPlayer(previousPosition, nextPosition, player->GetPosition(), player->GetCollisionRadius()))
	{
		// Player Body Damage
		const int playerBodyDamage = player->GetBodyDamageVsProjectile();

		const int penetrationDamage = playerBodyDamage * TANK_BODY_DAMAGE_TO_PENETRATION_SCALE;

		// 実Damage
		float actualDamage = m_damage;

		if (m_bulletHealth < penetrationDamage)
		{
			const float damageRate = static_cast<float>(m_bulletHealth) / static_cast<float>(penetrationDamage);

			actualDamage = m_damage * damageRate;
		}

		// PlayerへDamage
		BulletImpact::AtHit(
		    previousPosition, nextPosition, m_levelScale, true, [&](const Vector3& end)
		    { return IsHitPlayer(previousPosition, end, player->GetPosition(), player->GetCollisionRadius()); });
		player->TakeDamage(actualDamage);
		if (player->GetHealth().IsDead())
			GiveOwnerScore(PlayerProgress::GetTankKillReward(player->GetScore()));

		// Bullet HP減少
		m_bulletHealth -= penetrationDamage;

		if (m_bulletHealth <= 0)
		{
			DeleteGO(this);

			return;
		}
	}

	// Enemy
	bool destroyedByEnemy = false;

	// Enemy判定
	// CollisionGridでもQueryGOsでも
	// 共通で使える。
	auto enemyCheck = [&](Enemy* enemy)
	{
		if (enemy == nullptr)
		{
			return true;
		}

		// 発射した本人
		if (enemy == m_owner)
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

		// Enemy Body Damage
		const int enemyBodyDamage = enemy->GetBodyDamageVsProjectile();

		const int penetrationDamage = enemyBodyDamage * TANK_BODY_DAMAGE_TO_PENETRATION_SCALE;

		// 実Damage
		float actualDamage = m_damage;

		if (m_bulletHealth < penetrationDamage)
		{
			const float damageRate = static_cast<float>(m_bulletHealth) / static_cast<float>(penetrationDamage);

			actualDamage = m_damage * damageRate;
		}

		// EnemyへDamage
		// プレイヤーへ報酬を渡さず、撃破した場合は発射元へスコアを加算する
		BulletImpact::AtHit(previousPosition, nextPosition, m_levelScale, true,
		                    [&](const Vector3& end) { return enemy->IsHit(previousPosition, end, m_radius); });
		const int reward = enemy->GetExperienceReward();
		enemy->TakeDamage(actualDamage, false);
		if (enemy->IsDead())
			GiveOwnerScore(reward);

		// Bullet HP減少
		m_bulletHealth -= penetrationDamage;

		if (m_bulletHealth <= 0)
		{
			destroyedByEnemy = true;

			return false;
		}

		return true;
	};

	// CollisionGrid
	// 近くのEnemyだけ調べる。
	if (g_collisionGrid != nullptr)
	{
		g_collisionGrid->QueryEnemies(previousPosition, nextPosition, COLLISION_QUERY_MARGIN, enemyCheck);
	}
	else
	{
		// Gridがない場合の保険
		QueryGOs<Enemy>("enemy", enemyCheck);
	}

	if (destroyedByEnemy)
	{
		DeleteGO(this);

		return;
	}

	// Shape
	// Defenderの弾・トラップは図形を傷つけずに通過する。
	// 通常の敵弾や、プレイヤー被弾・弾同士の相殺処理は変えない。
	if (m_ignoreShapes)
	{
		if (hitStage)
		{
			BulletImpact::Emit(nextPosition, m_levelScale, true);
			DeleteGO(this);
		}
		else
			m_position = nextPosition;
		return;
	}

	bool destroyedByShape = false;

	auto shapeCheck = [&](ShapeBox* shape)
	{
		if (shape == nullptr)
		{
			return true;
		}

		if (!shape->IsAlive())
		{
			return true;
		}
		if (IsDrone() && m_shapeContactCooldown > 0.0f)
			return true;

		// Hit
		if (!shape->IsHit(previousPosition, nextPosition, m_radius))
		{
			return true;
		}
		if (IsDrone())
			m_shapeContactCooldown = 0.12f;

		// Shape Body Damage
		const int shapeBodyDamage = shape->GetBodyDamage();

		const int penetrationDamage = shapeBodyDamage * SHAPE_BODY_DAMAGE_TO_PENETRATION_SCALE;

		// 実Damage
		float actualDamage = m_damage;

		if (m_bulletHealth < penetrationDamage)
		{
			const float damageRate = static_cast<float>(m_bulletHealth) / static_cast<float>(penetrationDamage);

			actualDamage = m_damage * damageRate;
		}

		// ShapeへDamage
		// 敵弾なので報酬なし
		BulletImpact::AtHit(previousPosition, nextPosition, m_levelScale, true,
		                    [&](const Vector3& end) { return shape->IsHit(previousPosition, end, m_radius); });
		shape->AddImpulse(nextPosition - previousPosition, 38.0f);
		if (m_kind == Kind::SquareDrone && TryConvertShape(*shape, actualDamage))
			return false;
		shape->TakeDamage(actualDamage, false);
		if (!shape->IsAlive())
			GiveOwnerScore(shape->GetExperienceReward());

		// Bullet HP減少
		m_bulletHealth -= penetrationDamage;

		if (m_bulletHealth <= 0)
		{
			destroyedByShape = true;

			return false;
		}

		return true;
	};

	// CollisionGrid
	if (!m_bossProjectile && g_collisionGrid != nullptr)
	{
		g_collisionGrid->QueryShapes(previousPosition, nextPosition, COLLISION_QUERY_MARGIN, shapeCheck);
	}
	else if (!m_bossProjectile)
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
		BulletImpact::Emit(nextPosition, m_levelScale, true);
		DeleteGO(this);
		return;
	}

	// 移動確定
	m_position = nextPosition;
}

// Render
void EnemyBullet::Render(RenderContext& rc)
{
	// EnemyBulletRenderer側で
	// インスタンシング描画。

	(void)rc;
}

// Playerとの衝突
bool EnemyBullet::IsHitPlayer(const Vector3& start, const Vector3& end, const Vector3& playerPosition,
                              float playerRadius) const
{
	Vector3 center = playerPosition;

	center.y += playerRadius;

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

	const float hitRadius = playerRadius + m_radius;

	return distanceSquared <= hitRadius * hitRadius;
}

// PlayerBulletとの衝突
// XZ平面上で判定。
bool EnemyBullet::IsHitByBullet(const Vector3& start, const Vector3& end, float bulletRadius) const
{
	if (IsDead())
	{
		return false;
	}

	const float movementX = end.x - start.x;

	const float movementZ = end.z - start.z;

	const float toCenterX = m_position.x - start.x;

	const float toCenterZ = m_position.z - start.z;

	const float lengthSquared = movementX * movementX + movementZ * movementZ;

	float t = 0.0f;

	if (lengthSquared > 0.0001f)
	{
		t = (toCenterX * movementX + toCenterZ * movementZ) / lengthSquared;

		if (t < 0.0f)
		{
			t = 0.0f;
		}

		if (t > 1.0f)
		{
			t = 1.0f;
		}
	}

	const float closestX = start.x + movementX * t;

	const float closestZ = start.z + movementZ * t;

	const float differenceX = m_position.x - closestX;

	const float differenceZ = m_position.z - closestZ;

	const float distanceSquared = differenceX * differenceX + differenceZ * differenceZ;

	const float hitRadius = m_radius + bulletRadius;

	return distanceSquared <= hitRadius * hitRadius;
}
