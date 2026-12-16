#include "stdafx.h"

#include "TankWeapon.h"
#include "GunnerSettings.h"
#include "TankStatsFormula.h"
#include "Trap.h"
#include "TrapperSettings.h"
#include "Player.h"
#include "AudioManager.h"
#include "Bullet.h"
#include "DefenderBoss.h"
#include "Enemy.h"
#include "ShapeBox.h"

#include <algorithm>
#include <cmath>

namespace
{
	// Trapper 本家値
	// Reload Lv0～7
	// 23,21,19,18,16,15,14,12 tick
	const int TRAPPER_RELOAD_TICKS[8] = {23, 21, 19, 18, 16, 15, 14, 12};
	const int MEGA_TRAPPER_RELOAD_TICKS[8] = {50, 46, 42, 38, 35, 32, 29, 27};
	const float MEGA_TRAPPER_SPEED_MULTIPLIER = 2.5f;
	const float MEGA_TRAP_SHOT_EFFECT_SCALE = 1.55f;

	// Diep.ioでは1tick = 0.04秒。
	const float DIEP_TICK_SECONDS = 0.04f;

	// Bullet Speed
	// Tank基準の2倍。
	const float TRAPPER_SPEED_MULTIPLIER = 2.0f;
} // namespace

// FireTrapper
void TankWeapon::FireTrapper(const Vector3& playerPosition, const Vector3& aimDirection, bool rearTrap)
{
	Player* player = FindGO<Player>("player");

	if (player == nullptr)
	{
		return;
	}

	Vector3 direction = aimDirection;

	direction.y = 0.0f;

	const float directionLengthSquared = direction.x * direction.x + direction.z * direction.z;

	if (directionLengthSquared <= 0.0001f)
	{
		return;
	}

	direction.Normalize();

	const auto tankClass = player->GetEvolution().GetCurrentClass();
	const bool mega = tankClass == PlayerEvolution::MegaTrapper;
	const bool tri = tankClass == PlayerEvolution::TriTrapper;
	if (tri)
		direction = TrapperSettings::GetTriDirection(direction, m_triTrapperStep);

	// Stat Level
	const int bulletDamageLevel = player->GetStats().GetLevel(PlayerStats::BulletDamage);

	const int bulletPenetrationLevel = player->GetStats().GetLevel(PlayerStats::BulletPenetration);

	// Trap Damage
	// 本家:
	// 8.4 + 3.6 × Bullet Damage
	// 通常弾と同様、命中時まで小数を保持する。
	float damage = mega ? 12.6f + 5.4f * bulletDamageLevel
	                    : TankStatsFormula::GetTrapperDamage(bulletDamageLevel);
	if (tankClass == PlayerEvolution::Overtrapper)
		damage = TankStatsFormula::GetBulletDamage(bulletDamageLevel) * 2.0f;

	// Trap Penetration
	// 本家:
	// 3 + 2.25 × Bullet Penetration
	// Bolv.ioは100倍内部スケール。
	const int penetration = rearTrap
	    ? GunnerSettings::REAR_TRAP_PENETRATION_BASE + GunnerSettings::REAR_TRAP_PENETRATION_PER_POINT * bulletPenetrationLevel
	    : mega ? static_cast<int>(std::lround(450.0f + 337.5f * bulletPenetrationLevel))
	           : 300 + 225 * bulletPenetrationLevel;

	// Projectile同士のDamage
	// Damageの25%を100倍スケール。
	const int collisionDamage = static_cast<int>(std::lround(damage * 25.0f));

	// Speed
	const float speed = player->GetBulletSpeed() * (mega ? MEGA_TRAPPER_SPEED_MULTIPLIER : TRAPPER_SPEED_MULTIPLIER);

	// Level Scale
	const int currentLevel = player->GetProgress().GetLevel();

	const float levelScale = TankStatsFormula::GetLevelScale(currentLevel);

	// 発射位置
	Vector3 firePosition = playerPosition;

	firePosition.y += 30.0f * levelScale;

	const float launcherLength = mega ? TrapperSettings::MEGA_LAUNCHER_LENGTH
	                                 : rearTrap ? GunnerSettings::REAR_LAUNCHER_LENGTH : TrapperSettings::LAUNCHER_LENGTH;
	const float launcherOffset = mega ? TrapperSettings::MEGA_LAUNCHER_OFFSET : TrapperSettings::LAUNCHER_OFFSET;
	const float muzzle = TrapperSettings::LAUNCHER_TIP * launcherLength + launcherOffset + 6.0f;
	firePosition += direction * (muzzle * levelScale);

	// Trap生成
	Trap* trap = NewGO<Trap>(0, "trap");

	if (trap == nullptr)
	{
		return;
	}

	const float launcherWidth = mega ? TrapperSettings::MEGA_LAUNCHER_WIDTH
	                                : rearTrap ? GunnerSettings::REAR_LAUNCHER_WIDTH : TrapperSettings::LAUNCHER_WIDTH;
	// 砲口の外径にトラップの描画と当たり判定をそろえる。
	const float trapScale = TrapperSettings::LAUNCHER_MUZZLE_RADIUS * launcherWidth / Trap::BASE_RADIUS;
	trap->Init(firePosition, direction, damage, speed, penetration, collisionDamage, levelScale * trapScale,
	           tri ? 10.0f / Trap::DEFAULT_LIFETIME : 1.0f);

	player->NotifyShotFired(firePosition, direction, mega ? MEGA_TRAP_SHOT_EFFECT_SCALE : 1.0f);
	if (auto* audio = FindGO<AudioManager>("audioManager"))
		audio->PlayShootSE();
	if (tri)
		m_triTrapperStep = (m_triTrapperStep + 1) % TrapperSettings::TRI_LAUNCHER_COUNT;

	m_twinFireLeft = true;
}

void TankWeapon::UpdateDrones(const Player& player, const Vector3& position, const Vector3& direction,
                                   float deltaTime, bool steer, bool repel)
{
	const auto tankClass = player.GetEvolution().GetCurrentClass();
	const bool overseer = PlayerEvolution::UsesManualDrones(tankClass);
	const bool overlord = tankClass == PlayerEvolution::Overlord;
	const bool necromancer = tankClass == PlayerEvolution::Necromancer;
	const bool manager = tankClass == PlayerEvolution::Manager;
	const bool hybrid = tankClass == PlayerEvolution::Hybrid;
	const int spawnerCount = (manager || hybrid) ? 1 : overlord ? 4 : 2;
	const int droneLimit = overseer ? TrapperSettings::OVERSEER_DRONE_LIMIT : TrapperSettings::DRONE_LIMIT;
	constexpr float COMMAND_DISTANCE = 780.0f;
	constexpr float DEFENSE_RANGE = 900.0f;
	constexpr int SPAWN_TICKS[] = {90, 83, 76, 69, 63, 58, 53, 48};
	const auto& stats = player.GetStats();
	const float scale = player.GetLevelScale();
	const Vector3 center = position + Vector3::AxisY * (30.0f * scale);

	Vector3 target = Vector3::Zero;
	float closest = DEFENSE_RANGE * DEFENSE_RANGE;
	const auto consider = [&](const Vector3& candidate)
	{
		const Vector3 offset = candidate - center;
		const float distanceSquared = offset.x * offset.x + offset.z * offset.z;
		if (distanceSquared < closest)
		{
			closest = distanceSquared;
			target = candidate;
		}
	};
	QueryGOs<Enemy>("enemy", [&](Enemy* enemy)
	{
		if (enemy && !enemy->IsDead())
			consider(enemy->GetPosition());
		return true;
	});
	const auto* boss = FindGO<DefenderBoss>("defenderBoss");
	if (boss && boss->IsFighting())
		consider(boss->GetPosition());
	QueryGOs<ShapeBox>("shapeBox", [&](ShapeBox* shape)
	{
		if (shape && shape->IsAlive())
			consider(shape->GetCenter());
		return true;
	});

	if (tankClass == PlayerEvolution::Factory)
	{
		const bool hasTarget = steer || repel || closest < DEFENSE_RANGE * DEFENSE_RANGE;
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
		return;
	}

	if (tankClass == PlayerEvolution::Battleship)
	{
		const auto battleshipDestination = [&](int spawner)
		{
			if (spawner < 2 && steer)
				return center + direction * (repel ? -COMMAND_DISTANCE : COMMAND_DISTANCE);
			if (closest < DEFENSE_RANGE * DEFENSE_RANGE)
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
		return;
	}

	if (overseer)
		m_dronePatrolAngle = std::fmod(m_dronePatrolAngle + deltaTime, 6.28318531f);

	const auto destination = [&](int slot)
	{
		if (steer || repel)
		{
			const Vector3 side = TrapperSettings::GetOverseerSpawnerDirection(direction, 0);
			const int column = necromancer ? slot % 8 : slot;
			const float spacing = (static_cast<float>(column) - 3.5f) * 36.0f * scale;
			const float depth = necromancer ? (slot / 8) * 45.0f * scale : 0.0f;
			return center + direction * ((repel ? -1.0f : 1.0f) * (COMMAND_DISTANCE - depth)) + side * spacing;
		}
		if (closest < DEFENSE_RANGE * DEFENSE_RANGE)
			return target;

		if (overseer)
		{
			const int ringSize = necromancer ? 12 : TrapperSettings::OVERSEER_DRONE_LIMIT;
			const float angle = m_dronePatrolAngle + (slot % ringSize) * 6.28318531f / ringSize;
			const float radius = 125.0f + (slot / ringSize) * 50.0f;
			return center + Vector3(std::sin(angle), 0.0f, std::cos(angle)) * (radius * scale);
		}
		const Vector3 rear = hybrid ? direction * -1.0f : TrapperSettings::GetTriDirection(direction, slot + 1);
		if (hybrid)
		{
			const Vector3 side(rear.z, 0.0f, -rear.x);
			return center + (rear * 86.0f + side * (slot == 0 ? -22.0f : 22.0f)) * scale;
		}
		return center + rear * (86.0f * scale);
	};

	bool occupied[TrapperSettings::NECROMANCER_MAX_DRONES] = {};
	QueryGOs<Bullet>("bullet", [&](Bullet* bullet)
	{
		if (bullet && bullet->IsDrone() && !bullet->IsDead() && bullet->IsOverseerDrone() == overseer &&
		    bullet->IsSquareDrone() == necromancer)
		{
			occupied[bullet->GetDroneSlot()] = true;
			bullet->SetDroneDestination(destination(bullet->GetDroneSlot()));
		}
		return true;
	});
	if (necromancer)
		return;

	m_droneReload = std::fmax(0.0f, m_droneReload - deltaTime);
	if (m_droneReload > 0.0f)
		return;

	const int damageLevel = stats.GetLevel(PlayerStats::BulletDamage);
	// 引用のTank弾10に対するドローン9.75をBolv.ioの弾威力へ換算する。
	const float damage = TankStatsFormula::GetBulletDamage(damageLevel) * (overseer ? 1.4f : 0.975f);
	const float health = 400.0f + 300.0f * stats.GetLevel(PlayerStats::BulletPenetration);
	const float muzzle = TrapperSettings::DRONE_SPAWNER_TIP * TrapperSettings::DRONE_SPAWNER_LENGTH +
	                     TrapperSettings::DRONE_SPAWNER_OFFSET + 40.0f * TrapperSettings::DRONE_MODEL_SCALE;
	bool firedSpawner[2] = {};
	int nextOverlordSpawner = 0;
	for (int slot = 0; slot < droneLimit; ++slot)
	{
		const int spawner = overlord ? nextOverlordSpawner : slot % spawnerCount;
		if (occupied[slot] || (overseer && !overlord && firedSpawner[spawner]))
			continue;
		Bullet* drone = NewGO<Bullet>(0, "bullet");
		if (!drone)
			break;
		const Vector3 facing = hybrid ? direction * -1.0f : manager ? direction : overseer ? TrapperSettings::GetManualSpawnerDirection(direction, spawner, overlord)
		                                : TrapperSettings::GetTriDirection(direction, slot + 1);
		drone->Init(center + facing * (muzzle * scale), facing, damage, stats.GetBulletSpeedValue() * (overseer ? 0.8f : 1.0f),
		            health, damage * 100.0f, scale);
		drone->ConfigureDrone(slot, destination(slot), overseer);
		if (!overlord)
			firedSpawner[spawner] = true;
		const int reloadTicks = SPAWN_TICKS[stats.GetLevel(PlayerStats::Reload)];
		m_droneReload = (overseer || hybrid) ? (60.0f / (manager ? 34.0f : 17.0f)) * reloadTicks / SPAWN_TICKS[0]
		                        : reloadTicks * DIEP_TICK_SECONDS;
		if (hybrid || (overlord && ++nextOverlordSpawner == spawnerCount))
			break;
	}
}

// GetTrapperReloadInterval
float TankWeapon::GetTrapperReloadInterval(int reloadLevel, bool mega) const
{
	if (reloadLevel < 0)
	{
		reloadLevel = 0;
	}

	if (reloadLevel > 7)
	{
		reloadLevel = 7;
	}

	const int* reloadTicks = mega ? MEGA_TRAPPER_RELOAD_TICKS : TRAPPER_RELOAD_TICKS;
	return static_cast<float>(reloadTicks[reloadLevel]) * DIEP_TICK_SECONDS;
}
