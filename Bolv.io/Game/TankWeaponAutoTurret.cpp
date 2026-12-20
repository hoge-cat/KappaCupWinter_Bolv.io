#include "stdafx.h"
#include "TankWeapon.h"
#include "Player.h"
#include "Bullet.h"
#include "Enemy.h"
#include "DefenderBoss.h"
#include "ShapeBox.h"
#include "AudioManager.h"
#include "GunnerSettings.h"
#include "TrapperSettings.h"
#include "TankStatsFormula.h"
#include <algorithm>
#include <cmath>

void TankWeapon::UpdateAutoTurret(Player& player, const Vector3& position, const Vector3& forward,
                                  float deltaTime)
{
	constexpr float AUTO_TRAPPER_RANGE = 900.0f;
	const auto tankClass = player.GetEvolution().GetCurrentClass();
	const bool autoGunner = tankClass == PlayerEvolution::AutoGunner;
	const bool autoSmasher = tankClass == PlayerEvolution::AutoSmasher;
	const float acquireRange = autoGunner ? GunnerSettings::AUTO_GUNNER_ACQUIRE_RANGE : AUTO_TRAPPER_RANGE;
	const float acquireRangeSquared = acquireRange * acquireRange;
	constexpr float BULLET_SIZE = 0.75f;
	if (m_autoTurretReload > 0.0f)
		m_autoTurretReload -= deltaTime;

	const float levelScale = player.GetLevelScale();
	const float turretHeight = (30.0f + TrapperSettings::AUTO_TURRET_HEIGHT) * levelScale;
	const Vector3 turretPosition = position + Vector3::AxisY * turretHeight;
	float closestSquared = acquireRangeSquared;
	std::uintptr_t selectedTarget = 0;
	bool retainedTarget = false;
	Vector3 targetDirection = Vector3::Zero;
	const auto consider = [&](const Vector3& target, const IGameObject* enemy)
	{
		const Vector3 offset = target - turretPosition;
		const float distanceSquared = offset.x * offset.x + offset.z * offset.z;
		const auto identity = reinterpret_cast<std::uintptr_t>(enemy);
		const float trackRange = GunnerSettings::AUTO_GUNNER_TRACK_RANGE;
		const bool keep = autoGunner && identity != 0 && identity == m_autoTurretTarget &&
		                  distanceSquared <= trackRange * trackRange;
		if (distanceSquared > 0.0001f && (keep || (!retainedTarget && distanceSquared < closestSquared)))
		{
			closestSquared = distanceSquared;
			targetDirection = offset;
			selectedTarget = identity;
			retainedTarget = keep;
		}
	};

	QueryGOs<Enemy>("enemy", [&](Enemy* enemy)
	{
		if (enemy && !enemy->IsDead() && !enemy->IsCloaked())
			consider(enemy->GetPosition() + Vector3::AxisY * enemy->GetCollisionRadius(), enemy);
		return true;
	});
	const auto* boss = FindGO<DefenderBoss>("defenderBoss");
	if (boss && boss->IsFighting())
		consider(boss->GetPosition() + Vector3::AxisY * 48.0f, boss);

	if (tankClass == PlayerEvolution::AutoTrapper || targetDirection.LengthSq() == 0.0f)
	{
		QueryGOs<ShapeBox>("shapeBox", [&](ShapeBox* shape)
		{
			if (shape && shape->IsAlive())
				consider(shape->GetCenter(), nullptr);
			return true;
		});
	}

	m_autoTurretTarget = autoGunner ? selectedTarget : 0;
	if (targetDirection.LengthSq() == 0.0f)
	{
		m_autoTurretReload = std::fmax(0.0f, m_autoTurretReload);
		if (autoGunner)
			m_autoTurretDirection = forward;
		else
		{
			const float yaw = std::atan2(m_autoTurretDirection.x, m_autoTurretDirection.z) + deltaTime * 0.6f;
			m_autoTurretDirection = Vector3(std::sin(yaw), 0.0f, std::cos(yaw));
		}
		return;
	}

	targetDirection.Normalize();
	m_autoTurretDirection = targetDirection;
	if (m_autoTurretReload > 0.0f)
		return;

	Bullet* bullet = NewGO<Bullet>(0, "bullet");
	if (!bullet)
		return;

	const auto& stats = player.GetStats();
	const int damageLevel = stats.GetLevel(PlayerStats::BulletDamage);
	const int maxLevel = player.GetMaxUpgradeLevel(PlayerStats::BulletDamage);
	const float damage = autoGunner ? GetAutoGunnerTurretDamage(damageLevel)
	                   : autoSmasher ? GetAutoSmasherTurretDamage(damageLevel, maxLevel)
	                                 : GetAutoTrapperTurretDamage(damageLevel);
	const int collisionDamage = static_cast<int>(std::lround(damage * 25.0f));
	const float muzzle = 50.0f * TrapperSettings::AUTO_TURRET_BARREL_LENGTH + 6.0f * BULLET_SIZE;
	const Vector3 shotPosition = turretPosition + targetDirection * (muzzle * levelScale);
	const float speed = TankStatsFormula::GetBulletSpeed(stats.GetLevel(PlayerStats::BulletSpeed), maxLevel);
	const int penetration = TankStatsFormula::GetBulletPenetration(stats.GetLevel(PlayerStats::BulletPenetration), maxLevel);
	bullet->Init(shotPosition, targetDirection, damage, speed * 1.2f,
	             static_cast<float>(penetration), collisionDamage, levelScale * BULLET_SIZE);
	const float reload = TankStatsFormula::GetReloadInterval(stats.GetLevel(PlayerStats::Reload), maxLevel);
	m_autoTurretReload = m_autoTurretReload > -reload ? reload + m_autoTurretReload : reload;
	if (autoSmasher)
		player.NotifyShotFired(shotPosition, targetDirection, BULLET_SIZE);
	if (auto* audio = FindGO<AudioManager>("audioManager"))
		audio->PlayShootSE();
}

void TankWeapon::UpdatePeripheralTurrets(const Player& player, const Vector3& position, const Vector3& aim,
                                        float deltaTime, bool manual, int count)
{
	constexpr float range = 900.0f;
	constexpr float trackingRange = 1100.0f;
	const bool auto5 = count == 5;
	const Vector3& mountForward = player.IsAutoSpinEnabled() ? player.GetAimDirection() : Vector3::AxisZ;
	const float scale = player.GetLevelScale();
	const Vector3 center = position + Vector3::AxisY * ((30.0f + TrapperSettings::AUTO3_TURRET_HEIGHT) * scale);
	struct Turret
	{
		Vector3 outward = Vector3::Zero;
		Vector3 pivot = Vector3::Zero;
		Vector3 target = Vector3::Zero;
		float distanceSquared = 0.0f;
		bool hasEnemy = false;
		bool manual = false;
		std::uintptr_t targetId = 0;
		Vector3 targetPosition = Vector3::Zero;
	};
	std::array<Turret, 5> turrets{};
	auto& targets = m_peripheralTargetsScratch;
	targets.clear();
	int manualTurret = -1;
	float bestAim = -1.0f;
	Vector3 planarAim(aim.x, 0.0f, aim.z);
	if (planarAim.LengthSq() > 0.0001f)
		planarAim.Normalize();

	for (int i = 0; i < count; ++i)
	{
		auto& turret = turrets[i];
		turret.distanceSquared = range * range;
		turret.outward = TrapperSettings::GetPeripheralTurretDirection(mountForward, i, count);
		turret.pivot = center + turret.outward * (TrapperSettings::AUTO3_TURRET_OFFSET * scale);
		const float alignment = turret.outward.x * planarAim.x + turret.outward.z * planarAim.z;
		turret.manual = auto5 && manual && alignment > 0.0f;
		if (manual && alignment > bestAim && alignment > 0.0f)
		{
			manualTurret = i;
			bestAim = alignment;
		}
	}
	if (!auto5 && manualTurret >= 0)
		turrets[manualTurret].manual = true;

	const auto consider = [&](const Vector3& position, const IGameObject* object, PeripheralTargetPriority priority)
	{
		if (auto5)
		{
			const Vector3 offset = position - center;
			const float distanceSquared = offset.x * offset.x + offset.z * offset.z;
			const float collectionRange = trackingRange + TrapperSettings::AUTO3_TURRET_OFFSET * scale;
			if (distanceSquared <= collectionRange * collectionRange)
				targets.push_back({position, reinterpret_cast<std::uintptr_t>(object), priority, distanceSquared, 0});
			return;
		}
		const bool enemy = priority == PeripheralTargetPriority::Enemy;
		for (int i = 0; i < count; ++i)
		{
			auto& turret = turrets[i];
			if (turret.manual || (!enemy && turret.hasEnemy))
				continue;
			Vector3 offset = position - turret.pivot;
			offset.y = 0.0f;
			const float distanceSquared = offset.LengthSq();
			const float facing = turret.outward.x * offset.x + turret.outward.z * offset.z;
			if (distanceSquared > 0.0001f && distanceSquared < turret.distanceSquared && facing >= 0.0f)
			{
				turret.target = offset;
				turret.distanceSquared = distanceSquared;
				turret.hasEnemy = enemy;
			}
		}
	};

	QueryGOs<Enemy>("enemy", [&](Enemy* enemy)
	{
		if (enemy && !enemy->IsDead() && !enemy->IsCloaked())
			consider(enemy->GetPosition(), enemy, PeripheralTargetPriority::Enemy);
		return true;
	});
	const auto* boss = FindGO<DefenderBoss>("defenderBoss");
	if (boss && boss->IsFighting())
		consider(boss->GetPosition(), boss, PeripheralTargetPriority::Enemy);

	// オート5は敵、クラッシャー、通常図形の順に割り当てる。
	QueryGOs<ShapeBox>("shapeBox", [&](ShapeBox* shape)
	{
		if (shape && shape->IsAlive())
			consider(shape->GetCenter(), shape,
			         shape->IsCrasher() ? PeripheralTargetPriority::Crasher : PeripheralTargetPriority::Shape);
		return true;
	});

	const auto& stats = player.GetStats();
	const float bulletSpeed = stats.GetBulletSpeedValue();
	if (auto5)
	{
		const auto assign = [&](int index, PeripheralTarget& target, float maxDistance)
		{
			auto& turret = turrets[index];
			if (turret.manual || turret.targetId || target.assigned >= 2)
				return;
			Vector3 offset = target.position - turret.pivot;
			offset.y = 0.0f;
			const float distanceSquared = offset.LengthSq();
			if (distanceSquared <= 0.0001f || distanceSquared > maxDistance * maxDistance ||
			    turret.outward.x * offset.x + turret.outward.z * offset.z < 0.0f)
				return;

			if (target.id == m_peripheralTargets[index] && deltaTime > 0.0001f)
			{
				Vector3 step = target.position - m_peripheralTargetPositions[index];
				step.y = 0.0f;
				const float predictionTime = std::fmin(0.30f, std::sqrt(distanceSquared) / bulletSpeed * 0.45f);
				const float predictionFrames = std::fmin(12.0f, predictionTime / deltaTime);
				const Vector3 predicted = offset + step * predictionFrames;
				if (turret.outward.x * predicted.x + turret.outward.z * predicted.z >= 0.0f)
					offset = predicted;
			}
			turret.target = offset;
			turret.targetId = target.id;
			turret.targetPosition = target.position;
			++target.assigned;
		};

		std::stable_sort(targets.begin(), targets.end(), [](const PeripheralTarget& a, const PeripheralTarget& b)
		{
			return a.priority == b.priority ? a.distanceSquared < b.distanceSquared : a.priority < b.priority;
		});

		// 同じ優先度では追尾を維持する。
		for (const auto priority : {PeripheralTargetPriority::Enemy, PeripheralTargetPriority::Crasher,
		                            PeripheralTargetPriority::Shape})
		{
			for (auto& target : targets)
			{
				if (target.priority != priority)
					continue;
				for (int i = 0; i < count; ++i)
					if (target.id == m_peripheralTargets[i])
						assign(i, target, trackingRange);
			}
			for (auto& target : targets)
			{
				if (target.priority != priority)
					continue;
				// 旋回範囲を抜けた追尾対象を、射線が通る隣の砲台へ引き継ぐ。
				const bool tracked = std::find(m_peripheralTargets.begin(), m_peripheralTargets.end(), target.id) !=
				                     m_peripheralTargets.end();
				for (int i = 0; i < count; ++i)
					assign(i, target, tracked ? trackingRange : range);
			}
		}
	}

	const float interval = 0.6f * stats.GetReloadInterval() / TankStatsFormula::GetReloadInterval(0);
	const float damage = TankStatsFormula::GetBulletDamage(stats.GetLevel(PlayerStats::BulletDamage)) * 0.4f;
	bool fired = false;
	for (int i = 0; i < count; ++i)
	{
		const auto& turret = turrets[i];
		m_peripheralTargets[i] = turret.targetId;
		m_peripheralTargetPositions[i] = turret.targetPosition;
		Vector3 direction = turret.manual ? planarAim : turret.target;
		const bool hasTarget = direction.LengthSq() > 0.0f;
		if (hasTarget)
			direction.Normalize();
		m_peripheralTurretDirections[i] = hasTarget ? direction : turret.outward;

		float& cooldown = m_peripheralTurretReload[i];
		if (cooldown > 0.0f)
			cooldown -= deltaTime;
		if (!hasTarget || cooldown > 0.0f)
		{
			cooldown = std::fmax(0.0f, cooldown);
			continue;
		}
		auto* bullet = NewGO<Bullet>(0, "bullet");
		if (!bullet)
			continue;
		constexpr float bulletScale = TrapperSettings::AUTO3_BULLET_SCALE;
		constexpr float muzzle = 50.0f * TrapperSettings::AUTO3_BARREL_LENGTH + 6.0f * bulletScale;
		bullet->Init(turret.pivot + direction * (muzzle * scale), direction, damage, bulletSpeed,
		             static_cast<float>(stats.GetBulletPenetrationValue()), std::round(damage * 25.0f), scale * bulletScale);
		cooldown = cooldown > -interval ? interval + cooldown : interval;
		fired = true;
	}
	if (fired)
		if (auto* audio = FindGO<AudioManager>("audioManager"))
			audio->PlayShootSE();
}
