#include "stdafx.h"
#include "TankWeapon.h"
#include "TankStatsFormula.h"
#include "TrapperSettings.h"
#include "Player.h"
#include "Bullet.h"

void TankWeapon::UpdateFactoryDrones(const Player& player, const Vector3& center, const Vector3& direction,
                                      const Vector3& target, float deltaTime, bool steer, bool repel, bool targetInRange,
                                      float COMMAND_DISTANCE)
{
	const auto& stats = player.GetStats();
	const float scale = player.GetLevelScale();
	const bool hasTarget = steer || repel || targetInRange;
	const Vector3 focus = steer || repel ? center + direction * COMMAND_DISTANCE : target;
	bool occupied[TrapperSettings::FACTORY_DRONE_LIMIT] = {};
	const auto guide = [&](Bullet& drone)
	{
		const int slot = drone.GetDroneSlot();
		occupied[slot] = true;
		if (!hasTarget)
		{
			const float angle = slot * 6.28318531f / TrapperSettings::FACTORY_DRONE_LIMIT;
			drone.SetDroneDestination(center + Vector3(std::sin(angle), 0.0f, std::cos(angle)) * (110.0f * scale));
			drone.SetFactoryAim(Vector3::Zero);
			return;
		}

		Vector3 toward = focus - drone.GetPosition();
		toward.y = 0.0f;
		const float distance = toward.Length();
		if (distance > 0.001f)
			toward *= 1.0f / distance;
		else
			toward = direction;

		const Vector3 tangent(-toward.z, 0.0f, toward.x);
		const float separation = 110.0f * scale;
		Vector3 destination = focus - toward * separation;
		if (repel && distance < 55.0f * scale)
			destination = focus;
		else if (repel && distance > 240.0f * scale)
			destination = drone.GetPosition() - toward * COMMAND_DISTANCE;
		else if (repel || distance <= separation * 1.4f)
			destination = focus - toward * separation + tangent * (75.0f * scale);

		drone.SetDroneDestination(destination);
		drone.SetFactoryAim(toward * (repel ? -1.0f : 1.0f));
	};
	QueryGOs<Bullet>("bullet", [&](Bullet* drone)
	{
		if (drone && drone->IsFactoryDrone() && !drone->IsDead())
			guide(*drone);
		return true;
	});
	m_droneReload = std::fmax(0.0f, m_droneReload - deltaTime);
	if (m_droneReload > 0.0f)
		return;

	for (int slot = 0; slot < TrapperSettings::FACTORY_DRONE_LIMIT; ++slot)
	{
		if (occupied[slot])
			continue;
		auto* drone = NewGO<Bullet>(0, "bullet");
		if (!drone)
			return;
		const float reloadFactor = stats.GetReloadInterval() / TankStatsFormula::GetReloadInterval(0);
		const float damage = TankStatsFormula::GetBulletDamage(stats.GetLevel(PlayerStats::BulletDamage));
		const float health = 400.0f + 300.0f * stats.GetLevel(PlayerStats::BulletPenetration);
		const float muzzle = TrapperSettings::FACTORY_SPAWNER_OFFSET + 15.0f * TrapperSettings::FACTORY_SPAWNER_LENGTH;
		const Vector3 exitDirection = direction;
		drone->Init(center + exitDirection * ((muzzle + 30.0f * TrapperSettings::FACTORY_DRONE_SCALE) * scale),
		            exitDirection, damage * 2.8f, stats.GetBulletSpeedValue() * 0.65f, health, damage * 280.0f, scale);
		drone->ConfigureFactoryDrone(slot, damage * 0.16f, static_cast<float>(stats.GetBulletPenetrationValue()),
		                             stats.GetBulletSpeedValue(), 0.6f * reloadFactor);
		guide(*drone);
		m_droneReload = (60.0f / 34.0f) * reloadFactor;
		return;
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
