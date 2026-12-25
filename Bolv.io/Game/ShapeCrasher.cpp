#include "stdafx.h"
#include "ShapeBox.h"
#include "ArenaBounds.h"
#include "Player.h"
#include "Enemy.h"

Vector3 ShapeBox::GetCrasherVelocity(float deltaTime)
{
	constexpr float detectionRadius = 650.0f;
	const auto* player = FindGO<Player>("player");
	const Vector3 center = GetCenter();
	Vector3 targetOffset = Vector3::Zero;
	std::uintptr_t targetId = 0;
	float nearestSquared = detectionRadius * detectionRadius;
	const auto consider = [&](const IGameObject* target, const Vector3& position)
	{
		const auto id = reinterpret_cast<std::uintptr_t>(target);
		if (targetId != 0 && targetId == m_crasherTarget)
			return;
		Vector3 offset = position - center;
		offset.y = 0.0f;
		const float distanceSquared = offset.LengthSq();
		if (id == m_crasherTarget || distanceSquared < nearestSquared)
		{
			targetId = id;
			targetOffset = offset;
			nearestSquared = distanceSquared;
		}
	};
	if (player && !player->GetHealth().IsDead() && !player->IsCloaked())
		consider(player, player->GetPosition());
	QueryGOs<Enemy>("enemy", [&](Enemy* enemy)
	{
		if (enemy && !enemy->IsDead() && !enemy->IsCloaked())
			consider(enemy, enemy->GetPosition());
		return targetId == 0 || targetId != m_crasherTarget;
	});
	m_crasherTarget = targetId;
	constexpr float patrolSpeed = 85.0f;
	Vector3 travel = targetOffset;
	const float speed = targetId ? (m_type == Type::LargeCrasher ? 135.0f : 190.0f) : patrolSpeed;
	if (!targetId)
	{
		constexpr float radius = ArenaBounds::CRASHER_PATROL_RADIUS;
		// 追跡が終わった位置から外周へ戻り、そのまま同じ方向へ巡回する。
		const float angle = std::atan2(center.z, center.x) + patrolSpeed * deltaTime / radius;
		travel = Vector3(radius * std::cos(angle) - center.x, 0.0f, radius * std::sin(angle) - center.z);
	}
	const float distance = travel.Length();
	Vector3 velocity = Vector3::Zero;
	if (distance > 0.001f)
	{
		velocity = travel * std::fmin(speed / distance, 1.0f / deltaTime);
		m_rotationAngle = std::atan2(-travel.x, -travel.z);
	}
	return velocity;
}
