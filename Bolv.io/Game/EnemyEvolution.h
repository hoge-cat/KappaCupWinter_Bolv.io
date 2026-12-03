#pragma once

/// <summary>
/// 敵戦車の進化先を管理する。
/// </summary>
class EnemyEvolution
{
public:
	enum TankClass
	{
		Basic,
		Twin,
		Sniper,
		MachineGun,
		FlankGuard,
		Smasher,
		Sprayer
	};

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
	TankClass m_tankClass = Basic;

	BuildType m_buildType = Balanced;
};