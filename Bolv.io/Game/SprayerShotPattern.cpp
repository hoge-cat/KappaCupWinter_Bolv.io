#include "stdafx.h"
#include "SprayerShotPattern.h"
#include "TankStatsFormula.h"

void SprayerShotPattern::Advance(float deltaTime)
{
	if (deltaTime <= 0.0f)
	{
		return;
	}
	// 入力がない間に過ぎた発射時刻を蓄積しない。
	m_largeRemaining = m_largeRemaining > 0.0f ? m_largeRemaining - deltaTime : 0.0f;
	m_smallRemaining = m_smallRemaining > 0.0f ? m_smallRemaining - deltaTime : 0.0f;
}

float SprayerShotPattern::NextReloadTime(float remaining, float interval)
{
	// 大きな処理落ちから復帰しても、過去の分をまとめて発射しない。
	return remaining > -interval ? remaining + interval : interval;
}

SprayerShotPattern::Shots SprayerShotPattern::ConsumeShots(int reloadLevel)
{
	const float largeInterval = GetReloadInterval(false, reloadLevel);
	const float smallInterval = GetReloadInterval(true, reloadLevel);
	if (!m_started)
	{
		// 最初は大弾だけを発射し、次の大弾に合わせて小弾を撃ち始める。
		m_started = true;
		m_smallRemaining = largeInterval;
	}

	Shots shots;
	if (m_largeRemaining <= 0.0f)
	{
		shots.large = true;
		m_largeRemaining = NextReloadTime(m_largeRemaining, largeInterval);
	}
	if (m_smallRemaining <= 0.0f)
	{
		shots.smallShot = true;
		m_smallRemaining = NextReloadTime(m_smallRemaining, smallInterval);
	}
	return shots;
}

void SprayerShotPattern::Reset()
{
	m_largeRemaining = 0.0f;
	m_smallRemaining = 0.0f;
	m_started = false;
}

float SprayerShotPattern::GetDamageMultiplier(bool smallShot)
{
	// 大弾はMachine Gunと同じ、小弾はその1/7の威力。
	// 参考: https://diepio.fandom.com/wiki/Sprayer
	const float largeDamage = TankStatsFormula::GetMachineGunBulletDamageMultiplier();
	return smallShot ? largeDamage / 7.0f : largeDamage;
}

float SprayerShotPattern::GetReloadInterval(bool smallShot, int reloadLevel)
{
	// 大弾はマシンガン、小弾は通常のTankと同じ間隔。大小を別々に進める。
	return smallShot ? TankStatsFormula::GetReloadInterval(reloadLevel)
	                 : TankStatsFormula::GetPlayerMachineGunReloadInterval(reloadLevel);
}

float SprayerShotPattern::GetMuzzleDistanceMultiplier(bool smallShot)
{
	// 既存モデルは先端が50。弾の半径分だけ前に出し、共通Fireの基準56で割る。
	const float length = smallShot ? SMALL_BARREL_LENGTH : LARGE_BARREL_LENGTH;
	const float size = smallShot ? SMALL_BULLET_SIZE : 1.0f;
	return (50.0f * length + 6.0f * size) / 56.0f;
}

float SprayerShotPattern::GetSpreadDegrees(bool smallShot)
{
	// 小砲身は直進寄り、大砲身はMachine Gunより少し散らばりを抑える。
	return smallShot ? 0.75f : 5.0f;
}
