#include "stdafx.h"
#include "EnemyWeapon.h"
#include "Enemy.h"
#include "EnemyBullet.h"
#include "ShapeBox.h"
#include "TrapperSettings.h"

#include <cmath>

namespace
{
	using Class = PlayerEvolution;
	using Kind = EnemyBullet::Kind;

	struct DroneSpec
	{
		int limit;
		int spawners;
		float perMinute;
		float damage;
		float speed;
		float size;
		float penetration;
		Kind kind;
	};

	DroneSpec GetDroneSpec(Class::TankClass tankClass, int reload)
	{
		switch (tankClass)
		{
		case Class::Overseer: return {8, 2, 34, 1.4f, 0.8f, 0.36f, 1.0f, Kind::Drone};
		case Class::Overlord: return {8, 4, 68, 1.4f, 0.8f, 0.36f, 1.0f, Kind::Drone};
		case Class::Manager: return {8, 1, 34, 1.4f, 0.8f, 0.36f, 1.0f, Kind::Drone};
		case Class::Hybrid: return {2, 1, 17, 0.975f, 1.0f, 0.36f, 1.0f, Kind::Drone};
		case Class::Overtrapper: return {2, 2, 17, 0.975f, 1.0f, 0.36f, 1.0f, Kind::Drone};
		case Class::Battleship: return {40, 4, 400, 0.15f, 1.2f, 0.20f, 1.0f, Kind::BattleshipDrone};
		case Class::Factory: return {6, 1, 34, 2.8f, 0.65f, 0.46f, 1.0f, Kind::FactoryDrone};
		case Class::Necromancer:
			return {TrapperSettings::GetNecromancerDroneLimit(reload), 0, 0, 0.838f, 0.8f, 1.6f, 0.85f, Kind::SquareDrone};
		default: return {};
		}
	}

	int CountDrones(const Enemy& owner)
	{
		int count = 0;
		QueryGOs<EnemyBullet>("enemyBullet", [&](EnemyBullet* drone)
		{
			if (drone && drone->GetOwner() == &owner && drone->IsDrone() && !drone->IsDead())
				++count;
			return true;
		});
		return count;
	}

	Vector3 SpawnerDirection(Class::TankClass type, const Vector3& forward, int index)
	{
		switch (type)
		{
		case Class::Hybrid: return forward * -1.0f;
		case Class::Overtrapper: return TrapperSettings::GetTriDirection(forward, index + 1);
		case Class::Battleship: return TrapperSettings::GetBattleshipSpawnerDirection(forward, index);
		case Class::Overseer:
		case Class::Overlord:
			return TrapperSettings::GetManualSpawnerDirection(forward, index, type == Class::Overlord);
		default: return forward;
		}
	}

	EnemyBullet* SpawnDrone(Enemy& enemy, const DroneSpec& spec, const Vector3& position, const Vector3& facing)
	{
		auto* drone = NewGO<EnemyBullet>(0, "enemyBullet");
		if (!drone)
			return nullptr;
		const float scale = enemy.GetLevelScale();
		const float damage = enemy.GetBulletDamage() * spec.damage;
		const int level = enemy.GetStats().GetLevel(EnemyStats::BulletPenetration);
		const bool battleship = spec.kind == Kind::BattleshipDrone;
		const float hp = battleship ? enemy.GetBulletPenetration() : (400.0f + 300.0f * level) * spec.penetration;
		drone->Init(position, facing, damage, enemy.GetBulletSpeed() * spec.speed, hp, damage * 100.0f,
		            scale * spec.size, &enemy);
		const float radius = (spec.kind == Kind::FactoryDrone ? 30.0f : spec.kind == Kind::SquareDrone ? 30.0f : 40.0f) * spec.size * scale;
		drone->ConfigureSpecial(spec.kind, radius, battleship ? 4.0f : 1.0f,
		                        spec.kind == Kind::FactoryDrone ? enemy.GetReloadInterval() : 0.0f);
		return drone;
	}
}

bool EnemyWeapon::TryConvertShape(Enemy& enemy, ShapeBox& shape, float damage)
{
	if (enemy.GetTankClass() != Class::Necromancer || !shape.CanRecruitAsDrone(damage))
		return false;
	const auto spec = GetDroneSpec(enemy.GetTankClass(), enemy.GetStats().GetLevel(EnemyStats::Reload));
	if (CountDrones(enemy) >= spec.limit || !SpawnDrone(enemy, spec, shape.GetCenter(), enemy.GetDirection()))
		return false;
	shape.ConsumeForDrone();
	return true;
}

void EnemyWeapon::UpdateDrones(Enemy& enemy, const Vector3& position, const Vector3& direction, float deltaTime)
{
	const auto tank = enemy.GetTankClass();
	const auto spec = GetDroneSpec(tank, enemy.GetStats().GetLevel(EnemyStats::Reload));
	if (!spec.limit)
		return;

	const bool attack = enemy.HasWeaponTarget();
	const float scale = enemy.GetLevelScale();
	const Vector3 center = position + Vector3::AxisY * (30.0f * scale);
	int count = 0;
	QueryGOs<EnemyBullet>("enemyBullet", [&](EnemyBullet* drone)
	{
		if (!drone || drone->GetOwner() != &enemy || !drone->IsDrone() || drone->IsDead())
			return true;
		const float bearing = m_dronePatrolAngle + count * 2.399963f;
		const float ring = (95.0f + 35.0f * (count / 8)) * scale;
		const Vector3 standby = center + Vector3(std::sin(bearing), 0.0f, std::cos(bearing)) * ring;
		drone->GuideDrone(attack ? enemy.GetTargetPosition() : standby, attack);
		++count;
		return true;
	});
	m_dronePatrolAngle = std::fmod(m_dronePatrolAngle + deltaTime, 6.2831853f);
	if (!spec.spawners || (tank == Class::Battleship && !attack))
		return;
	m_droneReload = std::fmax(m_droneReload - deltaTime, -deltaTime);
	if (m_droneReload > 0.0f || count >= spec.limit)
		return;

	const int batch = tank == Class::Battleship ? spec.spawners : 1;
	const float interval = batch * 60.0f / spec.perMinute * enemy.GetReloadInterval() / 0.6f;
	for (int i = 0; i < batch && count < spec.limit; ++i)
	{
		const int spawner = m_droneSpawner % spec.spawners;
		const Vector3 facing = SpawnerDirection(tank, direction, spawner);
		const Vector3 base = tank == Class::Battleship
		    ? TrapperSettings::GetBattleshipSpawnerPosition(center, direction, spawner, scale) : center;
		auto* drone = SpawnDrone(enemy, spec, base + facing * (50.0f * scale), facing);
		if (!drone)
			break;
		if (attack)
			drone->GuideDrone(enemy.GetTargetPosition(), true);
		m_droneSpawner = (spawner + 1) % spec.spawners;
		++count;
	}
	m_droneReload = std::fmax(0.0f, m_droneReload + interval);
}
