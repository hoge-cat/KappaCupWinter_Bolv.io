#include "stdafx.h"
#include "Enemy.h"
#include "Game.h"

#include <cmath>

namespace
{
	using Class = PlayerEvolution;

	float PreferredDistance(Class::TankClass tank)
	{
		switch (tank)
		{
		case Class::Ranger: case Class::Predator: return 690.0f;
		case Class::Sniper: case Class::Assassin: case Class::Stalker: case Class::Hunter:
		case Class::Streamliner: return 580.0f;
		case Class::Skimmer: case Class::Rocketeer: return 500.0f;
		case Class::Overseer: case Class::Overlord: case Class::Factory: case Class::Necromancer:
		case Class::Manager: case Class::Battleship: return 460.0f;
		case Class::Trapper: case Class::TriTrapper: case Class::MegaTrapper:
		case Class::AutoTrapper: case Class::Overtrapper: return 310.0f;
		case Class::TriAngle: case Class::Booster: case Class::Fighter: return 310.0f;
		case Class::Destroyer: case Class::Hybrid: case Class::Annihilator: return 180.0f;
		default: return 400.0f;
		}
	}

	Vector3 AngledAim(const Vector3& position, const Vector3& offset, float angle)
	{
		const float cosine = std::cos(angle);
		const float sine = std::sin(angle);
		return position + Vector3(offset.x * cosine + offset.z * sine, 0.0f,
		                          offset.z * cosine - offset.x * sine);
	}
}

void Enemy::UpdateCombatMovement(float deltaTime, float maxAimError, float aimChangeInterval)
{
	const auto tank = GetTankClass();
	const bool ram = m_evolution.GetBuildType() == EnemyEvolution::Rammer;
	const bool rearPropulsion = Class::UsesRearPropulsion(tank);
	const bool heavy = tank == Class::Destroyer || tank == Class::Hybrid || tank == Class::Annihilator;
	const bool reverseRecoil = heavy || tank == Class::PentaShot;
	const bool hasTarget = m_targeting.HasTarget();
	const bool retreating = m_targeting.IsRetreating();
	const bool evasive = m_targeting.IsTargetProjectile() || m_targeting.IsDodging();
	const bool travel = !hasTarget || retreating || evasive;
	Vector3 destination = m_targeting.GetMovementPosition();
	Vector3 aim = m_targeting.GetTargetPosition();
	Vector3 offset = aim - m_position;
	offset.y = 0.0f;
	const float distance = offset.Length();
	const float preferred = PreferredDistance(tank);
	m_heavyRetreatTime = std::fmax(0.0f, m_heavyRetreatTime - deltaTime);
	const bool ambush = Class::CanCloak(tank) && !retreating && !evasive &&
	    (!hasTarget || (ram && distance > 320.0f));
	EnemyMoveType move = travel ? EnemyMoveType::Travel : m_moveType;
	m_firePrimary = hasTarget;

	const auto* game = FindGO<Game>("game");
	const bool advanceToCenter = game && game->IsPentagonControlActive() && !PentagonControl::Contains(m_position) &&
	    !retreating && !evasive;
	if (advanceToCenter)
	{
		destination = Vector3::Zero;
		move = EnemyMoveType::Travel;
	}
	else if (ambush)
	{
		destination = m_position;
		m_firePrimary = false;
	}
	else if (travel)
	{
		const Vector3 path = destination - m_position;
		const float remaining = path.x * path.x + path.z * path.z;
		// 移動したい向きに後方砲を使う。重砲は逃げる方向の逆へ撃つ。
		if (rearPropulsion || (reverseRecoil && (retreating || ram)))
		{
			m_firePrimary = remaining > 55.0f * 55.0f && (hasTarget || ram || retreating);
			if (m_firePrimary)
				aim = m_position + path * (rearPropulsion ? 1.0f : -1.0f);
		}
	}
	else if (ram && reverseRecoil)
	{
		// 砲口を進路の逆へ向けて突進。至近距離では正面に撃って急ブレーキを掛けない。
		aim = m_position - offset;
		m_firePrimary = distance > GetCollisionRadius();
	}
	else if (heavy)
	{
		// 長いリロード中は間合いを取り、撃てるときだけ接近する。
		move = EnemyMoveType::KeepDistance;
		const bool ready = m_weapon.IsPrimaryReady(deltaTime);
		if (!ready && m_heavyRetreatTime > 0.0f && m_targeting.IsTargetTank())
		{
			const Vector3 away = offset.LengthSq() > 0.001f ? offset * (1.0f / distance) : m_direction;
			destination = m_position - away * 190.0f;
			move = EnemyMoveType::Travel;
			m_firePrimary = false;
		}
		else if (ready && distance > 490.0f && m_targeting.IsTargetTank())
		{
			aim = m_position - offset;
		}
		else
		{
			m_firePrimary = ready && distance <= preferred + 70.0f;
			if (m_firePrimary && m_targeting.IsTargetTank())
				m_heavyRetreatTime = 0.9f;
		}
	}
	else if (rearPropulsion && !ram)
	{
		move = EnemyMoveType::KeepDistance;
		if (tank == Class::Fighter && distance < preferred && m_targeting.IsTargetTank())
		{
			// 側面砲を敵に向けることで、反動で横へ抜けながら弾幕を維持できる。
			aim = AngledAim(m_position, offset, 1.57079633f);
		}
		else if (distance < preferred - 50.0f)
		{
			aim = m_position - offset;
		}
	}
	else if (tank == Class::TriTrapper || tank == Class::OctoTank)
	{
		m_combatSpin = std::fmod(m_combatSpin + deltaTime * 2.2f, 6.28318531f);
		move = EnemyMoveType::KeepDistance;
		aim = AngledAim(m_position, offset, m_combatSpin);
	}
	else if (tank == Class::GunnerTrapper && distance < 250.0f && m_targeting.IsTargetTank())
	{
		move = EnemyMoveType::KeepDistance;
		aim = m_position - offset;
		m_firePrimary = false;
	}
	else if (tank == Class::Necromancer && m_targeting.IsTargetShape() && CanRecruitMoreSquares())
	{
		move = EnemyMoveType::Chase;
	}
	else if (preferred != 400.0f && !ram)
	{
		move = EnemyMoveType::KeepDistance;
	}

	m_movement.Update(m_position, m_direction, destination, move, deltaTime,
	                  m_stats.GetMovementSpeedMultiplier(m_level), maxAimError, aimChangeInterval, aim, preferred);
}
