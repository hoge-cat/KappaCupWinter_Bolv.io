#include "stdafx.h"
#include "EnemyWeapon.h"
#include "Enemy.h"
#include "EnemyBullet.h"
#include "Player.h"
#include "ShapeBox.h"
#include "TrapperSettings.h"
#include "GunnerSettings.h"

#include <cmath>

namespace
{
	using Class = PlayerEvolution;

	int TrapCount(Class::TankClass tank)
	{
		switch (tank)
		{
		case Class::TriTrapper: return 3;
		case Class::Trapper: case Class::MegaTrapper: case Class::Overtrapper:
		case Class::AutoTrapper: case Class::GunnerTrapper: return 1;
		default: return 0;
		}
	}

	Vector3 Rotate(const Vector3& direction, float degrees)
	{
		return direction * std::cos(degrees * 0.01745329252f) +
		       Vector3(direction.z, 0, -direction.x) * std::sin(degrees * 0.01745329252f);
	}
}

void EnemyWeapon::UpdateSpecialWeapons(Enemy& enemy, const Vector3& position, const Vector3& direction,
                                       float deltaTime, bool hasTarget)
{
	const auto tank = enemy.GetTankClass();
	UpdateDrones(enemy, position, direction, deltaTime);
	UpdateTurrets(enemy, position, direction, deltaTime);

	m_sideReload = std::fmax(0.0f, m_sideReload - deltaTime);
	if (tank == Class::Fighter && hasTarget && m_sideReload <= 0.0f)
	{
		for (const float side : {-90.0f, 90.0f})
			if (Fire(enemy, position, direction, 0.0f, side, 0.8f, 0.95f, 0.96f))
				enemy.AddKnockback(Rotate(direction, side) * -1.0f, 6.8f);
		m_sideReload = enemy.GetReloadInterval() * (100.0f / 66.0f);
	}

	const int count = TrapCount(tank);
	m_trapReload = std::fmax(m_trapReload - deltaTime, -deltaTime);
	if (!count || !hasTarget || m_trapReload > 0.0f)
		return;
	const bool mega = tank == Class::MegaTrapper;
	const bool rear = tank == Class::GunnerTrapper;
	const float width = mega ? TrapperSettings::MEGA_LAUNCHER_WIDTH
	    : rear ? GunnerSettings::REAR_LAUNCHER_WIDTH : TrapperSettings::LAUNCHER_WIDTH;
	const float length = mega ? TrapperSettings::MEGA_LAUNCHER_LENGTH
	    : rear ? GunnerSettings::REAR_LAUNCHER_LENGTH : TrapperSettings::LAUNCHER_LENGTH;
	const float damage = enemy.GetBulletDamage() * (mega ? 5.1f : 2.0f);
	const int penetrationLevel = enemy.GetStats().GetLevel(EnemyStats::BulletPenetration);
	const float penetration = rear ? GunnerSettings::REAR_TRAP_PENETRATION_BASE + GunnerSettings::REAR_TRAP_PENETRATION_PER_POINT * penetrationLevel
	    : tank == Class::Overtrapper ? 300 + 225 * penetrationLevel
	                                : enemy.GetBulletPenetration() * (mega ? 5.0f : 2.0f);
	const float scale = enemy.GetLevelScale();
	const Vector3 center = position + Vector3::AxisY * (30.0f * scale);
	const float radius = TrapperSettings::LAUNCHER_MUZZLE_RADIUS * width * scale;
	for (int i = 0; i < count; ++i)
	{
		const Vector3 facing = rear ? direction * -1.0f : TrapperSettings::GetTriDirection(direction, i);
		if (auto* trap = NewGO<EnemyBullet>(0, "enemyBullet"))
		{
			trap->Init(center + facing * ((50.0f * length + 6.0f) * scale), facing, damage,
			           enemy.GetBulletSpeed() * (mega ? 2.5f : 1.9f), penetration, damage * 25.0f,
			           radius / 14.0f, &enemy);
			trap->ConfigureSpecial(EnemyBullet::Kind::Trap, radius, count == 3 ? 10.0f : 24.0f);
		}
	}
	constexpr int standardTicks[] = {23, 21, 19, 18, 16, 15, 14, 12};
	constexpr int megaTicks[] = {50, 46, 42, 38, 35, 32, 29, 27};
	constexpr int rearTicks[] = {45, 42, 38, 35, 32, 29, 27, 24};
	const int* ticks = mega ? megaTicks : rear ? rearTicks : standardTicks;
	const float interval = (60.0f / (mega ? 30.0f : rear ? 34.0f : 66.0f)) *
	    ticks[enemy.GetStats().GetLevel(EnemyStats::Reload)] / ticks[0];
	m_trapReload = std::fmax(0.0f, m_trapReload + interval);
}

void EnemyWeapon::UpdateTurrets(Enemy& enemy, const Vector3& position, const Vector3& direction, float deltaTime)
{
	const auto tank = enemy.GetTankClass();
	const int peripheral = Class::GetPeripheralTurretCount(tank);
	const bool central = tank == Class::AutoGunner || tank == Class::AutoTrapper || tank == Class::AutoSmasher;
	if (!central && !peripheral)
		return;

	const float scale = enemy.GetLevelScale();
	const float range = tank == Class::AutoGunner ? GunnerSettings::AUTO_GUNNER_ACQUIRE_RANGE : 900.0f;
	const float interval = TankStatsFormula::GetReloadInterval(enemy.GetStats().GetLevel(EnemyStats::Reload),
	                                                           tank == Class::AutoSmasher ? 10 : 7);
	const float damage = TankStatsFormula::GetBulletDamage(enemy.GetStats().GetLevel(EnemyStats::BulletDamage),
	                                                       tank == Class::AutoSmasher ? 10 : 7) * (peripheral ? 0.4f : 0.3f);
	const int maxLevel = tank == Class::AutoSmasher ? 10 : 7;
	const float speed = TankStatsFormula::GetBulletSpeed(enemy.GetStats().GetLevel(EnemyStats::BulletSpeed), maxLevel);
	const float penetration = TankStatsFormula::GetBulletPenetration(enemy.GetStats().GetLevel(EnemyStats::BulletPenetration), maxLevel);
	const auto* player = FindGO<Player>("player");
	std::array<const IGameObject*, 5> assigned{};
	for (int i = 0; i < (central ? 1 : peripheral); ++i)
	{
		const Vector3 outward = central ? direction : TrapperSettings::GetPeripheralTurretDirection(direction, i, peripheral);
		const Vector3 pivot = position + Vector3::AxisY * ((30.0f + (central ? TrapperSettings::AUTO_TURRET_HEIGHT : TrapperSettings::AUTO3_TURRET_HEIGHT)) * scale) +
		    (central ? Vector3::Zero : outward * (TrapperSettings::AUTO3_TURRET_OFFSET * scale));
		const IGameObject* selected = nullptr;
		Vector3 aim = outward;
		float nearest = range * range;
		int priority = 3;
		const auto consider = [&](const IGameObject* candidate, const Vector3& point, int rank)
		{
			Vector3 offset = point - pivot;
			const float distance = offset.x * offset.x + offset.z * offset.z;
			if (distance <= 0.0001f || distance > range * range || rank > priority ||
			    (rank == priority && distance >= nearest) ||
			    (!central && outward.x * offset.x + outward.z * offset.z < 0.0f))
				return;
			if (tank == Class::Auto5)
			{
				int used = 0;
				for (int j = 0; j < i; ++j)
					if (assigned[j] == candidate)
						++used;
				if (used >= 2)
					return;
			}
			selected = candidate;
			aim = offset;
			nearest = distance;
			priority = rank;
		};
		if (player && !player->GetHealth().IsDead() && !player->IsCloaked())
			consider(player, player->GetPosition() + Vector3::AxisY * (30.0f * player->GetLevelScale()), 0);
		QueryGOs<Enemy>("enemy", [&](Enemy* other)
		{
			if (other && other != &enemy && !other->IsDead() && !other->IsCloaked())
				consider(other, other->GetPosition() + Vector3::AxisY * (30.0f * other->GetLevelScale()), 0);
			return true;
		});
		QueryGOs<ShapeBox>("shapeBox", [&](ShapeBox* shape)
		{
			if (shape && shape->IsAlive())
				consider(shape, shape->GetCenter(), tank == Class::AutoTrapper ? 0 : shape->IsCrasher() ? 1 : 2);
			return true;
		});
		assigned[i] = selected;
		aim.Normalize();
		m_turretDirections[i] = aim;
		float& cooldown = m_turretReload[i];
		cooldown = std::fmax(0.0f, cooldown - deltaTime);
		if (!selected || cooldown > 0.0f)
			continue;
		if (auto* bullet = NewGO<EnemyBullet>(0, "enemyBullet"))
		{
			bullet->Init(pivot + aim * (32.0f * scale), aim, damage, speed, penetration,
			             damage * 25.0f, scale * 0.75f, &enemy);
			bullet->SetFlightDirection(aim);
			if (tank == Class::AutoSmasher)
				enemy.AddKnockback(aim * -1.0f, 3.0f);
			cooldown = interval;
		}
	}
}
