#include "stdafx.h"
#include "Bullet.h"
#include "Player.h"
#include "TankStatsFormula.h"
#include "TankWeapon.h"
#include "TankVisual.h"
#include "TrapperSettings.h"

void TankVisual::UpdateBattleshipSpawners(const Vector3& modelPosition, const Vector3& direction)
{
		const Vector3 spawnerScale(TrapperSettings::BATTLESHIP_SPAWNER_WIDTH, TrapperSettings::BATTLESHIP_SPAWNER_HEIGHT,
		                           TrapperSettings::BATTLESHIP_SPAWNER_LENGTH);
		for (int i = 0; i < 4; ++i)
		{
			auto& spawner = m_battleshipSpawners[i];
			spawner.SetPosition(TrapperSettings::GetBattleshipSpawnerPosition(modelPosition, direction, i, m_levelScale));
			spawner.SetRotation(CreateBarrelRotation(TrapperSettings::GetBattleshipSpawnerDirection(direction, i) * -1.0f));
			spawner.SetScale(spawnerScale * m_levelScale);
			spawner.Update();
		}
}

void TankWeapon::UpdateBattleshipDrones(const Player& player, const Vector3& center, const Vector3& direction,
                                      const Vector3& target, float deltaTime, bool steer, bool repel, bool targetInRange,
                                      float COMMAND_DISTANCE, float DEFENSE_RANGE)
{
	const auto& stats = player.GetStats();
	const float scale = player.GetLevelScale();
	const auto battleshipDestination = [&](int spawner)
	{
		if (spawner < 2 && steer)
			return center + direction * (repel ? -COMMAND_DISTANCE : COMMAND_DISTANCE);
		if (targetInRange)
			return target;

		return center + TrapperSettings::GetBattleshipSpawnerDirection(direction, spawner) * DEFENSE_RANGE;
	};
	QueryGOs<Bullet>("bullet", [&](Bullet* drone)
	{
		if (drone && drone->IsBattleshipDrone() && !drone->IsDead())
			drone->SetDroneDestination(battleshipDestination(drone->GetDroneSlot()));
		return true;
	});
	const float reload = 0.6f * stats.GetReloadInterval() / TankStatsFormula::GetReloadInterval(0);
	const float damage = TankStatsFormula::GetBulletDamage(stats.GetLevel(PlayerStats::BulletDamage)) * 0.15f;
	for (int pair = 0; pair < 2; ++pair)
	{
		float& cooldown = m_battleshipReload[pair];
		cooldown -= deltaTime;
		if (cooldown > 0.0f)
			continue;
		if (pair == 0 && !steer)
		{
			cooldown = 0.0f;
			continue;
		}
		cooldown = std::fmax(0.0f, cooldown + reload);
		for (int spawner = pair * 2; spawner < pair * 2 + 2; ++spawner)
		{
			auto* drone = NewGO<Bullet>(0, "bullet");
			if (!drone)
				continue;
			const Vector3 facing = TrapperSettings::GetBattleshipSpawnerDirection(direction, spawner);
			const float muzzle = 15.0f * TrapperSettings::BATTLESHIP_SPAWNER_LENGTH + 8.0f;
			const Vector3 origin = TrapperSettings::GetBattleshipSpawnerPosition(center, direction, spawner, scale);
			drone->Init(origin + facing * (muzzle * scale), facing, damage, stats.GetBulletSpeedValue() * 1.2f,
			            static_cast<float>(stats.GetBulletPenetrationValue()), damage * 100.0f, scale);
			drone->ConfigureBattleshipDrone(spawner, battleshipDestination(spawner));
		}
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
