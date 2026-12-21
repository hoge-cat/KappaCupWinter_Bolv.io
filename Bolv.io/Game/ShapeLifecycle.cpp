#include "stdafx.h"
#include "ShapeBox.h"
#include "Bullet.h"
#include "BulletImpact.h"
#include "Player.h"
#include "Game.h"

void ShapeBox::UpdateRecovery(float deltaTime)
{
	const double maxHp = GetMaxHP();
	if (m_hp >= maxHp || deltaTime <= 0.0f)
		return;

	constexpr double recoveryDelay = 30.0;
	constexpr double recoveryRate = 0.20;
	const double elapsed = m_damageFreeTime + deltaTime;
	const double recoveryTime = std::fmax(0.0, elapsed - recoveryDelay);
	m_damageFreeTime = std::fmin(elapsed, recoveryDelay);
	m_hp = std::fmin(maxHp, m_hp + maxHp * recoveryRate * recoveryTime);
}

// ダメージ
bool ShapeBox::TryConvertToDrone()
{
	if (!IsAlive() || m_type != Type::Square || !Bullet::TryConvertSquare(*this))
		return false;

	ConsumeForDrone();
	return true;
}

bool ShapeBox::CanRecruitAsDrone(float damage) const
{
	return m_type == Type::Square && IsAlive() && damage > 0.0f && m_hp - damage < 0.0001f;
}

void ShapeBox::ConsumeForDrone()
{
	m_hp = 0.0f;
	m_pushVelocity = Vector3::Zero;
	m_respawnTimer = 5.0f;
}

void ShapeBox::TakeDamage(float damage, bool rewardPlayer, bool allowConversion)
{
	if (m_hp <= 0 || damage <= 0)
	{
		return;
	}

	if (allowConversion && m_hp - damage < 0.0001f && TryConvertToDrone())
		return;

	m_damageFreeTime = 0.0;
	m_hp -= damage;
	if (m_hp < 0.0001f)
	{
		m_hp = 0.0f;
	}

	if (m_hp <= 0)
	{
		BulletImpact::EmitDestruction(GetCenter(), GetCollisionRadius() / 48.0f, GetColor());
		m_pushVelocity = Vector3::Zero;
		// 図形の種類に応じた時間で再出現する。
		m_respawnTimer = m_type == Type::AlphaPentagon ? 45.0f : m_type == Type::LargeCrasher ? 18.0f : 5.0f;

		// 報酬
		Player* player = FindGO<Player>("player");

		const auto* game = FindGO<Game>("game");
		if (player != nullptr && rewardPlayer && (!game || !game->IsDefenderEncounterReady()))
		{
			player->AddExperience(GetExperienceReward());
		}
	}
}

// Update
void ShapeBox::Update()
{
	const float deltaTime = g_gameTime->GetFrameDeltaTime();
	if (m_hp > 0)
	{
		UpdateRecovery(deltaTime);
		UpdateMotion(deltaTime);
		return;
	}

	m_respawnTimer -= deltaTime;

	if (m_respawnTimer <= 0.0f)
	{
		if (m_hasZoneSpawn)
		{
			const auto* player = FindGO<Player>("player");
			if (player && !player->GetHealth().IsDead())
			{
				const Vector3 offset = player->GetPosition() - (m_spawnPosition + GetCenter() - m_position);
				const float clearance = GetCollisionRadius() + player->GetCollisionRadius() + 10.0f;
				if (offset.x * offset.x + offset.z * offset.z < clearance * clearance)
				{
					m_respawnTimer = 0.5f;
					return;
				}
			}
			m_position = m_spawnPosition;
		}
		SetType(m_type);
	}
}
