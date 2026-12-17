#pragma once

#include "TankStatsFormula.h"

/// <summary>
/// プレイヤーの能力強化を管理する。
/// </summary>
class PlayerStats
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

	/// <summary>
	/// 指定した能力を1段階強化する。
	/// </summary>
	bool Upgrade(StatType type);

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
	/// 強化段階の上限を取得する。
	/// </summary>
	int GetMaxLevel() const
	{
		return 7;
	}

	/// <summary>
	/// 強化段階の上限を取得する。
	/// </summary>
	int GetMaxLevel(StatType type, bool isSmasher) const;

	/// <summary>
	/// Smasherで強化できる能力か判定する。
	/// </summary>
	bool IsSmasherStat(StatType type) const;

	/// <summary>
	/// 弾に関する能力か判定する。
	/// </summary>
	bool IsBulletStat(StatType type) const;

	/// <summary>
	/// 弾に関する強化を戻し、使用したポイントを返す。
	/// </summary>
	int ResetBulletStats();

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

	// Movement Speed
	// レベル低下まで含める場合はこちら。
	/// <summary>
	/// 移動速度の倍率を取得する。
	/// </summary>
	float GetMovementSpeedMultiplier(int currentLevel) const
	{
		return TankStatsFormula ::GetMovementSpeedMultiplier(currentLevel, m_levels[MovementSpeed]);
	}

	// 既存コード互換
	// Level補正なし。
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
	/// 発射間隔を取得する。
	/// </summary>
	float GetReloadInterval() const
	{
		return TankStatsFormula ::GetReloadInterval(m_levels[Reload]);
	}

	/// <summary>
	/// 弾速を取得する。
	/// </summary>
	float GetBulletSpeedValue() const
	{
		return TankStatsFormula ::GetBulletSpeed(m_levels[BulletSpeed]);
	}

	/// <summary>
	/// 図形に対する体当たりの威力を取得する。
	/// </summary>
	int GetBodyDamageVsShape(int bonusLevels = 0) const
	{
		return TankStatsFormula ::GetBodyDamageVsShape(m_levels[BodyDamage], bonusLevels);
	}

	/// <summary>
	/// 戦車に対する体当たりの威力を取得する。
	/// </summary>
	int GetBodyDamageVsTank(int bonusLevels = 0) const
	{
		return TankStatsFormula ::GetBodyDamageVsTank(m_levels[BodyDamage], bonusLevels);
	}

	/// <summary>
	/// 弾に対する体当たりの威力を取得する。
	/// </summary>
	int GetBodyDamageVsProjectile(int bonusLevels = 0) const
	{
		return TankStatsFormula ::GetBodyDamageVsProjectile(m_levels[BodyDamage], bonusLevels);
	}

	// 既存コード互換
	/// <summary>
	/// 体当たりの威力を取得する。
	/// </summary>
	int GetBodyDamageValue() const
	{
		return GetBodyDamageVsShape();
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

private:
	int m_levels[StatCount] = {
	    0, // HealthRegen
	    0, // MaxHealth
	    0, // BodyDamage
	    0, // BulletSpeed
	    0, // BulletPenetration
	    0, // BulletDamage
	    0, // Reload
	    0  // MovementSpeed
	};
};