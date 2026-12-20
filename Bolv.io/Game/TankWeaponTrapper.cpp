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
	const bool basic = tankClass == PlayerEvolution::Trapper;
	const bool standardTrap = basic || tri || tankClass == PlayerEvolution::AutoTrapper;
	if (tri)
		direction = TrapperSettings::GetTriDirection(direction, m_triTrapperStep);

	// Stat Level
	const int bulletDamageLevel = player->GetStats().GetLevel(PlayerStats::BulletDamage);

	const int bulletPenetrationLevel = player->GetStats().GetLevel(PlayerStats::BulletPenetration);

	// Trap Damage
	// 本家:
	// 8.4 + 3.6 × Bullet Damage
	// 通常弾と同様、命中時まで小数を保持する。
	float damage = mega ? GetMegaTrapperDamage(bulletDamageLevel)
	                    : TankStatsFormula::GetTrapperDamage(bulletDamageLevel);
	if (standardTrap || rearTrap || tankClass == PlayerEvolution::Overtrapper)
		damage = TankStatsFormula::GetBulletDamage(bulletDamageLevel) * 2.0f;

	// Trap Penetration
	// 本家:
	// 3 + 2.25 × Bullet Penetration
	// Bolv.ioは100倍内部スケール。
	const int penetration = standardTrap ? TankStatsFormula::GetBulletPenetration(bulletPenetrationLevel) * 2
	    : rearTrap
	    ? GunnerSettings::REAR_TRAP_PENETRATION_BASE + GunnerSettings::REAR_TRAP_PENETRATION_PER_POINT * bulletPenetrationLevel
	    : mega ? GetMegaTrapperPenetration(bulletPenetrationLevel)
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
	const bool radialRepel = repel && (tankClass == PlayerEvolution::Overseer || overlord || necromancer || manager);
	const bool hybrid = tankClass == PlayerEvolution::Hybrid;
	const auto deployment = GetDroneDeployment(tankClass);
	const int spawnerCount = deployment.spawnerCount;
	const int droneLimit = overseer ? TrapperSettings::OVERSEER_DRONE_LIMIT : TrapperSettings::DRONE_LIMIT;
	constexpr float COMMAND_DISTANCE = 780.0f;
	constexpr float DEFENSE_RANGE = 900.0f;
	constexpr int SPAWN_TICKS[] = {90, 83, 76, 69, 63, 58, 53, 48};
	const auto& stats = player.GetStats();
	const float scale = player.GetLevelScale();
	const Vector3 center = position + Vector3::AxisY * (30.0f * scale);
	const Vector3 commandFocus = center + direction * COMMAND_DISTANCE;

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
		if (enemy && !enemy->IsDead() && !enemy->IsCloaked())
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
		UpdateFactoryDrones(player, center, direction, target, deltaTime, steer, repel, closest < DEFENSE_RANGE * DEFENSE_RANGE,
		                     COMMAND_DISTANCE);
		return;
	}

	if (tankClass == PlayerEvolution::Battleship)
	{
		UpdateBattleshipDrones(player, center, direction, target, deltaTime, steer, repel, closest < DEFENSE_RANGE * DEFENSE_RANGE,
		                     COMMAND_DISTANCE, DEFENSE_RANGE);
		return;
	}

	if (overseer)
		m_dronePatrolAngle = std::fmod(m_dronePatrolAngle + deltaTime, 6.28318531f);

	const auto destination = [&](int slot, const Vector3& dronePosition)
	{
		if (radialRepel)
		{
			Vector3 away = dronePosition - commandFocus;
			away.y = 0.0f;
			if (away.LengthSq() > 0.0001f)
				away.Normalize();
			else
				away = direction * -1.0f;
			return dronePosition + away * COMMAND_DISTANCE;
		}
		if (steer || repel)
		{
			const Vector3 side = TrapperSettings::GetOverseerSpawnerDirection(direction, 0);
			int column = slot;
			float depth = 0.0f;
			if (necromancer)
				GetNecromancerDroneCommandSlot(slot, column, depth);
			depth *= scale;
			const float spacing = (static_cast<float>(column) - 3.5f) * 36.0f * scale;
			return center + direction * ((repel ? -1.0f : 1.0f) * (COMMAND_DISTANCE - depth)) + side * spacing;
		}
		if (closest < DEFENSE_RANGE * DEFENSE_RANGE)
			return target;

		if (overseer)
		{
			const int ringSize = necromancer ? GetNecromancerPatrolRingSize() : TrapperSettings::OVERSEER_DRONE_LIMIT;
			const float angle = m_dronePatrolAngle + (slot % ringSize) * 6.28318531f / ringSize;
			const float radius = 125.0f + (slot / ringSize) * 50.0f;
			return center + Vector3(std::sin(angle), 0.0f, std::cos(angle)) * (radius * scale);
		}
		if (hybrid)
			return center + GetHybridDroneStandbyOffset(direction, slot) * scale;
		return center + TrapperSettings::GetTriDirection(direction, slot + 1) * (86.0f * scale);
	};

	bool occupied[TrapperSettings::NECROMANCER_MAX_DRONES] = {};
	QueryGOs<Bullet>("bullet", [&](Bullet* bullet)
	{
		if (bullet && bullet->IsDrone() && !bullet->IsDead() && bullet->IsOverseerDrone() == overseer &&
		    bullet->IsSquareDrone() == necromancer)
		{
			occupied[bullet->GetDroneSlot()] = true;
			bullet->SetDroneDestination(destination(bullet->GetDroneSlot(), bullet->GetPosition()));
		}
		return true;
	});
	if (necromancer || spawnerCount == 0)
		return;

	m_droneReload = std::fmax(0.0f, m_droneReload - deltaTime);
	if (m_droneReload > 0.0f)
		return;

	const int damageLevel = stats.GetLevel(PlayerStats::BulletDamage);
	// 引用のTank弾10に対するドローン9.75をBolv.ioの弾威力へ換算する。
	const float damage = TankStatsFormula::GetBulletDamage(damageLevel) * deployment.damage;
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
		const Vector3 spawnPosition = center + facing * (muzzle * scale);
		drone->Init(spawnPosition, facing, damage, stats.GetBulletSpeedValue() * deployment.speed,
		            health, damage * 100.0f, scale);
		drone->ConfigureDrone(slot, destination(slot, spawnPosition), overseer);
		if (!overlord)
			firedSpawner[spawner] = true;
		const int reloadTicks = SPAWN_TICKS[stats.GetLevel(PlayerStats::Reload)];
		m_droneReload = deployment.reloadAtZero > 0.0f ? deployment.reloadAtZero * reloadTicks / SPAWN_TICKS[0]
		                        : reloadTicks * DIEP_TICK_SECONDS;
		if (!overseer || (overlord && ++nextOverlordSpawner == spawnerCount))
			break;
	}
}

// GetTrapperReloadInterval
float TankWeapon::GetStandardTrapReloadInterval(int reloadLevel) const
{
	return (60.0f / 66.0f) * GetTrapperReloadInterval(reloadLevel, false) /
	       GetTrapperReloadInterval(0, false);
}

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

TankWeapon::DroneDeployment TankWeapon::GetDroneDeployment(PlayerEvolution::TankClass tankClass)
{
	switch (tankClass)
	{
	case PlayerEvolution::Overseer:
		return GetOverseerDroneDeployment();
	case PlayerEvolution::Overlord:
		return GetOverlordDroneDeployment();
	case PlayerEvolution::Manager:
		return GetManagerDroneDeployment();
	case PlayerEvolution::Hybrid:
		return GetHybridDroneDeployment();
	case PlayerEvolution::Overtrapper:
		return GetOvertrapperDroneDeployment();
	default:
		return {0, 0.0f, 0.0f, 0.0f};
	}
}
