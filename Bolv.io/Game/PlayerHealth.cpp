#include "stdafx.h"
#include "PlayerHealth.h"

void PlayerHealth::TakeDamage(float damage)
{
	if (damage <= 0 || IsDead())
	{
		return;
	}

	// 小数の被弾も含め、高速回復の待ち時間を最初から数え直す。
	m_damageFreeTime = 0.0;
	m_hp -= damage;

	// HPがマイナスにならないようにする。
	if (m_hp < 0.0001f)
	{
		m_hp = 0;
	}
}

void PlayerHealth::UpdateRegeneration(float deltaTime, float normalRegenPerSecond)
{
	if (deltaTime <= 0.0f || IsDead())
	{
		return;
	}

	// Wikiでは約30秒間の無被弾後に高速回復へ移行する。
	// 参考: https://diepio.fandom.com/wiki/Stats
	// 高速回復は通常回復と加算せず、最大HPの20%/秒へ切り替える。
	constexpr double HYPER_REGEN_RATE = 0.20;
	const double elapsed = m_damageFreeTime + deltaTime;
	// 閾値をまたぐフレームでは、30秒を超えた時間分だけ高速回復する。
	const double fastTime = std::fmin(static_cast<double>(deltaTime), std::fmax(0.0, elapsed - HYPER_REGEN_DELAY));
	m_damageFreeTime = std::fmin(elapsed, HYPER_REGEN_DELAY);

	const double normalAmount = std::fmax(0.0f, normalRegenPerSecond) * (static_cast<double>(deltaTime) - fastTime);
	Heal(normalAmount + m_maxHP * HYPER_REGEN_RATE * fastTime);
}
