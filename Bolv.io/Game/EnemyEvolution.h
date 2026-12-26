#pragma once
#include "PlayerEvolution.h"

/// <summary>
/// 敵戦車の進化先を管理する。
/// </summary>
class EnemyEvolution
{
public:
	using TankClass = PlayerEvolution::TankClass;

	enum BuildType
	{
		Balanced,
		TwinShooter,
		SniperShooter,
		RapidShooter,
		FlankShooter,
		Rammer
	};

	/// <summary>
	/// 生成時のレベルと能力配分を設定する。
	/// </summary>
	void Configure(int level, BuildType buildType);
	void ConfigureForInspection(TankClass tank, bool ram);
	static bool SupportsRammer(TankClass tank) { return RammerChance(tank) > 0; }

	/// <summary>
	/// 戦車の種類を取得する。
	/// </summary>
	TankClass GetTankClass() const
	{
		return m_tankClass;
	}

	/// <summary>
	/// 能力配分の種類を取得する。
	/// </summary>
	BuildType GetBuildType() const
	{
		return m_buildType;
	}

private:
	static int RammerChance(TankClass tank);
	TankClass m_tankClass = PlayerEvolution::Basic;

	BuildType m_buildType = Balanced;
};
