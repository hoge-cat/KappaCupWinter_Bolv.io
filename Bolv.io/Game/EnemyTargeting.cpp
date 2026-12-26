#include "stdafx.h"
#include "EnemyTargeting.h"
#include "Enemy.h"
#include "Player.h"
#include "ShapeBox.h"
#include "Bullet.h"
#include "EnemyBullet.h"
#include <cmath>
#include <cstdlib>
#include <limits>

namespace
{
	constexpr float SEARCH_RADIUS = 900.0f;
	constexpr float PROJECTILE_RADIUS = 450.0f;

	float DistanceSquared(const Vector3& a, const Vector3& b)
	{
		const float x = a.x - b.x, z = a.z - b.z;
		return x * x + z * z;
	}

	// 実際の当たり判定に入るコースだけを迎撃する。近くを通るだけの弾は無視する。
	bool IsIncoming(const Enemy& owner, const Vector3& position, const Vector3& velocity, float bulletRadius,
	                float remainingLifetime)
	{
		if (DistanceSquared(position, owner.GetPosition()) > PROJECTILE_RADIUS * PROJECTILE_RADIUS)
			return false;
		Vector3 center = owner.GetPosition();
		center.y += 30.0f * owner.GetLevelScale();
		const Vector3 offset = position - center;
		const float speedSquared = velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z;
		const float approach = offset.x * velocity.x + offset.y * velocity.y + offset.z * velocity.z;
		// 通過済み・停止済み・消滅直前の弾を追い続けない。
		if (speedSquared < .001f || approach >= 0 || remainingLifetime <= 0)
			return false;
		// 直近0.65秒だけ予測する。弾の半径と高さも通常の被弾判定とそろえる。
		const float predictionTime = std::fmin(.65f, remainingLifetime);
		return owner.IsHit(position, position + velocity * predictionTime, bulletRadius);
	}

	// 交戦方向から左右25度以内だけ迎撃する。現在の砲身方向で判定すると、
	// 迎撃を繰り返すたびに基準が横へずれてしまうため、戦車への方向を使う。
	bool IsWithinInterceptAngle(const Enemy& owner, const Vector3& aimPosition, const Vector3& forward)
	{
		Vector3 aim = aimPosition - owner.GetPosition();
		aim.y = 0;
		Vector3 reference = forward;
		reference.y = 0;
		if (aim.LengthSq() < .001f || reference.LengthSq() < .001f)
			return false;
		aim.Normalize();
		reference.Normalize();
		constexpr float COS_INTERCEPT_ANGLE = .9063078f; // cos(25度)
		return aim.x * reference.x + aim.z * reference.z >= COS_INTERCEPT_ANGLE;
	}

	Vector3 ProjectileAim(const Enemy& owner, const Vector3& position, const Vector3& velocity)
	{
		// 弾を追いかけず、射撃が届くまでの短い時間だけ先を狙う。
		const float distance = std::sqrt(DistanceSquared(owner.GetPosition(), position));
		const float time = std::fmin(.25f, distance / std::fmax(1.0f, owner.GetBulletSpeed()));
		return position + velocity * time;
	}

	template <class T, class Valid>
	bool RefreshObject(const char* name, const IGameObject* identity, Vector3& position, Valid valid)
	{
		bool found = false;
		QueryGOs<T>(name,
		            [&](T* object)
		            {
			            if (!object || object != identity || !valid(object))
				            return true;
			            position = object->GetPosition();
			            found = true;
			            return false;
		            });
		return found;
	}
}

float EnemyTargeting::RandomRange(float minValue, float maxValue)
{
	return minValue + (maxValue - minValue) * (static_cast<float>(std::rand()) / RAND_MAX);
}

void EnemyTargeting::Update(Enemy& owner, Player* player, float deltaTime)
{
	const bool wasRetreating = m_retreating;
	const float hpRate = static_cast<float>(owner.GetHP()) / std::fmax(1.0f, static_cast<float>(owner.GetMaxHP()));
	if (hpRate <= .30f)
		m_retreating = true;
	else if (hpRate >= .55f)
		m_retreating = false;
	m_combatTimer = std::fmax(0.0f, m_combatTimer - deltaTime);
	m_dodgeTimer = std::fmax(0.0f, m_dodgeTimer - deltaTime);
	m_reselectTimer -= deltaTime;
	const bool lostTarget = HasTarget() && !RefreshTarget(owner, player);
	if (lostTarget || m_reselectTimer <= 0 || wasRetreating != m_retreating)
	{
		SelectTarget(owner, player);
		// 全員が同時に切り替えず、現在の対象への優先度も少し残す。
		m_reselectTimer = m_targetType == TargetShape ? RandomRange(.10f, .18f) : RandomRange(.18f, .30f);
	}
	UpdateMovementTarget(owner, deltaTime);
}

bool EnemyTargeting::RefreshTarget(Enemy& owner, Player* player)
{
	bool valid = false;
	Vector3 velocity = Vector3::Zero;
	switch (m_targetType)
	{
	case TargetPlayer:
		valid = player && !player->GetHealth().IsDead() && !player->IsCloaked();
		if (valid)
			m_targetPosition = player->GetPosition();
		break;
	case TargetEnemy:
		valid = RefreshObject<Enemy>("enemy", m_targetObject, m_targetPosition,
		                             [&](Enemy* enemy) { return enemy != &owner && !enemy->IsDead() && !enemy->IsCloaked(); });
		break;
	case TargetShape:
		valid = RefreshObject<ShapeBox>("shapeBox", m_targetObject, m_targetPosition,
		                                [](ShapeBox* shape) { return shape->IsAlive(); });
		break;
	case TargetPlayerBullet:
		valid = RefreshObject<Bullet>("bullet", m_targetObject, m_targetPosition,
		                              [&](Bullet* bullet)
		                              {
			                              velocity = bullet->GetVelocity();
			                              if (bullet->IsDead() ||
			                                  !IsIncoming(owner, bullet->GetPosition(), bullet->GetVelocity(),
			                                              bullet->GetCollisionRadius(), bullet->GetRemainingLifetime()))
				                              return false;
			                              return true;
		                              });
		break;
	case TargetEnemyBullet:
		valid = RefreshObject<EnemyBullet>("enemyBullet", m_targetObject, m_targetPosition,
		                                   [&](EnemyBullet* bullet)
		                                   {
			                                   velocity = bullet->GetVelocity();
			                                   return !bullet->IsDead() && bullet->GetOwner() != &owner &&
			                                          IsIncoming(owner, bullet->GetPosition(), bullet->GetVelocity(),
			                                                     bullet->GetCollisionRadius(),
			                                                     bullet->GetRemainingLifetime());
		                                   });
		break;
	default:
		break;
	}
	if (valid && IsTargetProjectile())
	{
		m_targetPosition = ProjectileAim(owner, m_targetPosition, velocity);
		valid = IsWithinInterceptAngle(owner, m_targetPosition, m_interceptForward);
	}
	return valid && DistanceSquared(owner.GetPosition(), m_targetPosition) <= SEARCH_RADIUS * SEARCH_RADIUS;
}

void EnemyTargeting::SelectTarget(Enemy& owner, Player* player)
{
	const Vector3 position = owner.GetPosition();
	float bestScore = (std::numeric_limits<float>::max)();
	int bestPriority = 4;
	bool combatNearby = false;
	float threatDistance = SEARCH_RADIUS * SEARCH_RADIUS;
	TargetType selectedType = TargetNone;
	const IGameObject* selectedObject = nullptr;
	Vector3 selectedPosition = position;
	m_hasThreat = false;
	const auto consider = [&](TargetType type, const IGameObject* object, const Vector3& point, float weight)
	{
		const float distanceSquared = DistanceSquared(position, point);
		if (distanceSquared > SEARCH_RADIUS * SEARCH_RADIUS)
			return;
		const bool projectile = type == TargetPlayerBullet || type == TargetEnemyBullet;
		const bool tank = type == TargetPlayer || type == TargetEnemy;
		if (projectile && !IsWithinInterceptAngle(owner, point, m_interceptForward))
			return;
		const bool closeTank = tank && distanceSquared <= 600.0f * 600.0f;
		if (projectile || closeTank)
			combatNearby = true;
		// 距離だけで図形が勝たないよう、危険度を先に比較する。
		// 直撃コースの弾 > 近い戦車 > 図形 > 遠い戦車。
		const int priority = projectile ? 0 : (tank ? ((closeTank || m_combatTimer > 0) ? 1 : 3) : 2);
		// プレイヤーと他の戦車は同じ基準。対象の維持補正は同じ優先度の中だけで使う。
		float score = std::sqrt(distanceSquared) * weight;
		if (object == m_targetObject && type == m_targetType)
			score *= .75f;
		if (priority < bestPriority || (priority == bestPriority && score < bestScore))
		{
			bestPriority = priority;
			bestScore = score;
			selectedType = type;
			selectedObject = object;
			selectedPosition = point;
		}
	};
	const auto threat = [&](const Vector3& point)
	{
		const float distance = DistanceSquared(position, point);
		if (distance < threatDistance)
		{
			threatDistance = distance;
			m_threatPosition = point;
			m_hasThreat = true;
		}
	};
	if (player && !player->GetHealth().IsDead() && !player->IsCloaked())
	{
		consider(TargetPlayer, player, player->GetPosition(), 1.0f);
		threat(player->GetPosition());
	}
	QueryGOs<Enemy>("enemy",
	                [&](Enemy* enemy)
	                {
		                if (!enemy || enemy == &owner || enemy->IsDead() || enemy->IsCloaked())
			                return true;
		                consider(TargetEnemy, enemy, enemy->GetPosition(), 1.0f);
		                threat(enemy->GetPosition());
		                return true;
	                });
	// 弾を評価する前に交戦相手への方向を確定する。相手がいなければ現在の向きを使う。
	m_interceptForward = (selectedType == TargetPlayer || selectedType == TargetEnemy) && bestPriority <= 1
	                         ? selectedPosition - position
	                         : owner.GetDirection();
	const bool canIntercept =
	    owner.GetMoveType() != EnemyMoveType::Chase && owner.GetTankClass() != PlayerEvolution::Smasher;
	QueryGOs<Bullet>("bullet",
	                 [&](Bullet* bullet)
	                 {
		                 if (!bullet || bullet->IsDead() ||
		                     !IsIncoming(owner, bullet->GetPosition(), bullet->GetVelocity(),
		                                 bullet->GetCollisionRadius(), bullet->GetRemainingLifetime()))
			                 return true;
		                 combatNearby = true;
		                 threat(bullet->GetPosition());
		                 if (canIntercept)
			                 consider(TargetPlayerBullet, bullet,
			                          ProjectileAim(owner, bullet->GetPosition(), bullet->GetVelocity()), .35f);
		                 return true;
	                 });
	QueryGOs<EnemyBullet>("enemyBullet",
	                      [&](EnemyBullet* bullet)
	                      {
		                      if (!bullet || bullet->IsDead() || bullet->GetOwner() == &owner ||
		                          !IsIncoming(owner, bullet->GetPosition(), bullet->GetVelocity(),
		                                      bullet->GetCollisionRadius(), bullet->GetRemainingLifetime()))
			                      return true;
		                      combatNearby = true;
		                      threat(bullet->GetPosition());
		                      if (canIntercept)
			                      consider(TargetEnemyBullet, bullet,
			                               ProjectileAim(owner, bullet->GetPosition(), bullet->GetVelocity()), .35f);
		                      return true;
	                      });
	if (combatNearby)
		m_combatTimer = 2.5f;
	// 交戦中は図形を選ばない。危険が去り、落ち着いたら図形狩りを再開する。
	if (!m_retreating && m_combatTimer <= 0)
		QueryGOs<ShapeBox>("shapeBox",
		                   [&](ShapeBox* shape)
		                   {
			                   if (shape && shape->IsAlive())
				                   consider(TargetShape, shape, shape->GetPosition(), .9f);
			                   return true;
		                   });
	if (!m_retreating && selectedType != TargetPlayerBullet && selectedType != TargetEnemyBullet &&
	    owner.CanRecruitMoreSquares())
	{
		float nearestSquare = SEARCH_RADIUS * SEARCH_RADIUS;
		QueryGOs<ShapeBox>("shapeBox", [&](ShapeBox* shape)
		{
			if (!shape || !shape->IsAlive() || shape->GetType() != ShapeBox::Type::Square)
				return true;
			const float distance = DistanceSquared(position, shape->GetCenter());
			if (distance < nearestSquare)
			{
				nearestSquare = distance;
				selectedType = TargetShape;
				selectedObject = shape;
				selectedPosition = shape->GetPosition();
			}
			return true;
		});
	}
	m_targetType = selectedType;
	m_targetObject = selectedObject;
	m_targetPosition = selectedPosition;
}

void EnemyTargeting::UpdateMovementTarget(const Enemy& owner, float deltaTime)
{
	const Vector3 position = owner.GetPosition();
	if (m_retreating && m_hasThreat)
	{
		Vector3 escape = position - m_threatPosition;
		escape.y = 0;
		if (escape.LengthSq() < .001f)
			escape = Vector3(1, 0, 0);
		escape.Normalize();
		// 壁へ逃げ続けて停止しないよう、端に近づいたら壁に沿って逃げる。
		if ((position.x > 1250 && escape.x > 0) || (position.x < -1250 && escape.x < 0))
		{
			escape.x = 0;
			if (std::fabs(escape.z) < .3f)
				escape.z = position.z > 0 ? -1.0f : 1.0f;
		}
		if ((position.z > 1250 && escape.z > 0) || (position.z < -1250 && escape.z < 0))
		{
			escape.z = 0;
			if (std::fabs(escape.x) < .3f)
				escape.x = position.x > 0 ? -1.0f : 1.0f;
		}
		escape.Normalize();
		m_movementPosition = position + escape * 350.0f;
	}
	else if (IsTargetProjectile() || IsDodging())
	{
		if (!IsDodging())
		{
			Vector3 towards = m_targetPosition - position;
			towards.y = 0;
			if (towards.LengthSq() < .001f)
				towards = Vector3(1, 0, 0);
			towards.Normalize();
			Vector3 side(-towards.z, 0, towards.x);
			side *= RandomRange(-1, 1) < 0 ? -1.0f : 1.0f;
			Vector3 destination = position + side * 180.0f;
			// 壁に向かう場合は逆側へ避ける。対象が変わっても横移動は短時間続ける。
			if (std::fabs(destination.x) > 1360 || std::fabs(destination.z) > 1360)
				destination = position - side * 180.0f;
			m_dodgePosition = destination;
			m_dodgeTimer = .45f;
		}
		m_movementPosition = m_dodgePosition;
	}
	else if (HasTarget())
	{
		m_movementPosition = m_targetPosition;
	}
	else
	{
		m_wanderTimer -= deltaTime;
		if (m_wanderTimer <= 0 || DistanceSquared(position, m_wanderPosition) < 40.0f * 40.0f)
		{
			m_wanderPosition = position + Vector3(RandomRange(-350, 350), 0, RandomRange(-350, 350));
			m_wanderPosition.x = std::fmax(-1250.0f, std::fmin(1250.0f, m_wanderPosition.x));
			m_wanderPosition.z = std::fmax(-1250.0f, std::fmin(1250.0f, m_wanderPosition.z));
			m_wanderTimer = RandomRange(2, 4);
		}
		m_movementPosition = m_wanderPosition;
		m_targetPosition = m_wanderPosition;
	}
}
