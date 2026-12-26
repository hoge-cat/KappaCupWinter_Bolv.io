#include "stdafx.h"
#include "EnemyBullet.h"
#include "Enemy.h"
#include "ShapeBox.h"
#include "ArenaBounds.h"
#include "TrapperSettings.h"

#include <cmath>
#include <cstdlib>
#include <functional>

bool EnemyBullet::IsDrone() const
{
	return m_kind == Kind::Drone || m_kind == Kind::SquareDrone ||
	       m_kind == Kind::FactoryDrone || m_kind == Kind::BattleshipDrone;
}

void EnemyBullet::ConfigureSpecial(Kind kind, float radius, float lifetime, float interval, bool reverseSpin)
{
	m_kind = kind;
	m_radius = radius;
	m_remainingTime = lifetime;
	m_launchSpeed = m_speed;
	if (kind == Kind::FactoryDrone)
		m_factoryVelocity = m_direction * (m_speed * 0.28f);
	m_destination = m_position + m_direction * 80.0f;
	m_payloadInterval = interval;
	m_payloadCooldown = kind == Kind::Rocket ? 0.30f : interval;
	m_payloadAngle = std::atan2(m_direction.x, m_direction.z);
	m_payloadSpin = reverseSpin ? -240.0f : 240.0f;
	const float mainDamageFactor = kind == Kind::Rocket ? 5.0f : kind == Kind::FactoryDrone ? 2.8f : 3.0f;
	m_payloadDamage = m_damage / mainDamageFactor * (kind == Kind::FactoryDrone ? 0.16f : 0.18f);
	m_payloadHealth = m_bulletHealth / (kind == Kind::Rocket ? 2.2f : 2.0f);
}

void EnemyBullet::GuideDrone(const Vector3& destination, bool attack)
{
	m_destination = destination;
	m_destination.y = m_position.y;
	m_attack = attack;
	if (m_kind != Kind::BattleshipDrone)
		m_remainingTime = 1.0f;
}

bool EnemyBullet::TryConvertShape(ShapeBox& shape, float damage)
{
	bool converted = false;
	QueryGOs<Enemy>("enemy", [&](Enemy* enemy)
	{
		if (enemy != m_owner || !enemy || enemy->IsDead())
			return true;
		converted = enemy->TryConvertShape(shape, damage);
		return false;
	});
	return converted;
}

void EnemyBullet::UpdateSpecial(float deltaTime)
{
	if (m_kind == Kind::Trap)
	{
		m_speed *= std::pow(0.01f, deltaTime);
		if (m_speed < 6.0f)
			m_speed = 0.0f;
	}
	if (m_kind == Kind::FactoryDrone)
	{
		const float limit = ArenaBounds::HALF_SIZE - m_radius - 2.0f;
		const Vector3 target(std::fmax(-limit, std::fmin(limit, m_destination.x)), m_position.y,
		                     std::fmax(-limit, std::fmin(limit, m_destination.z)));
		Vector3 separation = Vector3::Zero;
		QueryGOs<EnemyBullet>("enemyBullet", [&](EnemyBullet* other)
		{
			if (other && other != this && !other->IsDead() && other->m_kind == Kind::FactoryDrone && other->m_owner == m_owner)
			{
				separation += TrapperSettings::GetDroneSeparation(m_position - other->m_position,
				    (m_radius + other->m_radius) * 1.25f, std::less<const EnemyBullet*>{}(this, other) ? -1.0f : 1.0f);
			}
			return true;
		});
		TrapperSettings::UpdateDroneSteering(target - m_position, separation, m_launchSpeed, deltaTime,
		                                    m_factoryVelocity, m_direction);
	}
	else if (IsDrone())
	{
		Vector3 offset = m_destination - m_position;
		const float distance = offset.Length();
		if (distance > 0.001f)
			m_direction = offset * (1.0f / distance);
		m_speed = deltaTime > 0.0f ? std::fmin(m_launchSpeed, distance / deltaTime) : 0.0f;
	}
	if (m_payloadInterval <= 0.0f || (m_kind == Kind::FactoryDrone && !m_attack))
		return;

	constexpr float radiansPerDegree = 0.01745329252f;
	m_payloadAngle += m_payloadSpin * radiansPerDegree * deltaTime;
	m_payloadCooldown -= deltaTime;
	if (m_payloadCooldown > 0.0f)
		return;
	m_payloadCooldown = std::fmax(0.0f, m_payloadCooldown + m_payloadInterval);
	const bool rocket = m_kind == Kind::Rocket;
	const bool factory = m_kind == Kind::FactoryDrone;
	if (rocket)
		m_speed = std::fmin(1.9f * m_launchSpeed, m_speed + 0.18f * m_launchSpeed);
	const int count = m_kind == Kind::SkimmerShell ? 2 : 1;
	for (int i = 0; i < count; ++i)
	{
		const float angle = m_payloadAngle + i * 3.14159265f;
		Vector3 facing = factory ? m_factoryAim
		    : rocket ? m_direction * -1.0f : Vector3(std::sin(angle), 0.0f, std::cos(angle));
		if (rocket)
		{
			const float random = static_cast<float>(std::rand()) / RAND_MAX;
			const float spread = (2.0f * random - 1.0f) * 6.0f * radiansPerDegree;
			const Vector3 right(facing.z, 0.0f, -facing.x);
			facing = facing * std::cos(spread) + right * std::sin(spread);
		}
		if (auto* shot = NewGO<EnemyBullet>(0, "enemyBullet"))
		{
			const float speed = m_launchSpeed * (factory ? 1.0f / 0.65f : rocket ? 0.9f / 0.62f : 0.9f / 0.7f);
			const float childScale = factory ? m_levelScale * (0.45f / 0.46f)
			    : m_levelScale * (0.70f / (rocket ? TankStatsFormula::ROCKETEER_BULLET_SCALE : TankStatsFormula::SKIMMER_BULLET_SCALE));
			shot->Init(m_position + facing * (m_radius + 5.0f), facing, m_payloadDamage, speed, m_payloadHealth,
			           m_payloadDamage * 25.0f, childScale, m_owner);
			shot->m_remainingTime = factory ? 3.0f : 1.40f;
		}
	}
}
