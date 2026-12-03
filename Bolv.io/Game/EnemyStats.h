#pragma once

#include "TankStatsFormula.h"

/// <summary>
/// 敵戦車の能力強化を管理する。
/// </summary>
class EnemyStats
{
public:
	enum StatType
	{
		HealthRegen,
		MaxHealth,
		BodyDamage,
		BulletSpeed,
		BulletPenetration,
		BulletDamage,
		Reload,
		MovementSpeed,

		StatCount
	};

	EnemyStats();

	/// <summary>
	/// 管理している状態を初期化する。
	/// </summary>
	void Reset();

	/// <summary>
	/// 指定した能力を1段階強化する。
	/// </summary>
	bool Upgrade(StatType type, int maxLevel);

	/// <summary>
	/// 強化段階を取得する。
	/// </summary>
	int GetLevel(StatType type) const
	{
		return m_levels[type];
	}

	/// <summary>
	/// 最大HPを取得する。
	/// </summary>
	int GetMaxHealthValue(int currentLevel) const
	{
		return TankStatsFormula ::GetMaxHealth(currentLevel, m_levels[MaxHealth]);
	}

	/// <summary>
	/// 1秒あたりのHP回復量を取得する。
	/// </summary>
	float GetHealthRegenPerSecond(int maxHP) const
	{
		return TankStatsFormula ::GetHealthRegenPerSecond(maxHP, m_levels[HealthRegen]);
	}

	/// <summary>
	/// 戦車に対する体当たりの威力を取得する。
	/// </summary>
	int GetBodyDamageVsTank() const
	{
		return TankStatsFormula ::GetBodyDamageVsTank(m_levels[BodyDamage]);
	}

	/// <summary>
	/// 図形に対する体当たりの威力を取得する。
	/// </summary>
	int GetBodyDamageVsShape() const
	{
		return TankStatsFormula ::GetBodyDamageVsShape(m_levels[BodyDamage]);
	}

	/// <summary>
	/// 弾に対する体当たりの威力を取得する。
	/// </summary>
	int GetBodyDamageVsProjectile() const
	{
		return TankStatsFormula ::GetBodyDamageVsProjectile(m_levels[BodyDamage]);
	}

	/// <summary>
	/// 移動速度の倍率を取得する。
	/// </summary>
	float GetMovementSpeedMultiplier(int currentLevel) const
	{
		return TankStatsFormula ::GetMovementSpeedMultiplier(currentLevel, m_levels[MovementSpeed]);
	}

	// 既存コード互換。
	/// <summary>
	/// 移動速度の倍率を取得する。
	/// </summary>
	float GetMovementSpeedMultiplier() const
	{
		return TankStatsFormula ::GetMovementSpeedStatMultiplier(m_levels[MovementSpeed]);
	}

	/// <summary>
	/// 弾の威力を取得する。
	/// </summary>
	int GetBulletDamageValue() const
	{
		return TankStatsFormula ::GetBulletDamage(m_levels[BulletDamage]);
	}

	/// <summary>
	/// 弾速を取得する。
	/// </summary>
	float GetBulletSpeedValue() const
	{
		return TankStatsFormula ::GetBulletSpeed(m_levels[BulletSpeed]);
	}

	/// <summary>
	/// 弾の貫通力を取得する。
	/// </summary>
	int GetBulletPenetrationValue() const
	{
		return TankStatsFormula ::GetBulletPenetration(m_levels[BulletPenetration]);
	}

	/// <summary>
	/// 弾同士の衝突威力を取得する。
	/// </summary>
	int GetBulletCollisionDamageValue() const
	{
		return TankStatsFormula ::GetBulletCollisionDamage(m_levels[BulletDamage]);
	}

	/// <summary>
	/// 発射間隔を取得する。
	/// </summary>
	float GetReloadInterval() const
	{
		return TankStatsFormula ::GetReloadInterval(m_levels[Reload]);
	}

private:
	int m_levels[StatCount];
};