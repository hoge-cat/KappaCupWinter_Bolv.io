#pragma once

#include <vector>

// Playerの進化状態を管理する。
// 「現在のLv」と「現在のTankClass」から
// 今選択可能な進化先をすべて計算する。
// これにより、進化を保留してLvを上げても
// 過去の進化候補が消えない。
/// <summary>
/// レベルに応じた進化候補と現在の戦車を管理する。
/// </summary>
class PlayerEvolution
{
public:
	// 進化段階
	enum EvolutionStage
	{
		None,

		Level15,
		Level30,
		Level45
	};

	// Tank Class
	enum TankClass
	{
		// 初期
		Basic,

		// Lv15
		Twin,

		Sniper,

		MachineGun,

		FlankGuard,

		// Twin系 Lv30
		TripleShot,

		QuadTank,

		TwinFlank,

		// Sniper系 Lv30
		Assassin,

		Hunter,

		Trapper,

		// 特殊進化
		Smasher,

		// Lv45
		Sprayer,

		// Machine Gun系 Lv30
		Destroyer,

		// Triple Shot系 Lv45
		Triplet,
		PentaShot,
		SpreadShot,

		// Quad Tank系 Lv45
		OctoTank,

		// Twin Flank系 Lv45
		TripleTwin,

		// Assassin系 Lv45
		Ranger,
		Stalker,
		Predator,
		Streamliner,
		Gunner,
		GunnerTrapper,
		Annihilator,
		MegaTrapper,
		TriTrapper,
		AutoTrapper,
		Overtrapper,
		AutoGunner,
		Overseer,
		Overlord,
		Manager,
		Necromancer,
		Battleship,
		Factory,
		Hybrid,
		Auto3,
		Auto5,
		Spike,
		Landmine,
		AutoSmasher,
		TriAngle,
		Booster,
		Fighter,
		Skimmer,
		Rocketeer,
		TankClassCount
	};

	static bool UsesRearPropulsion(TankClass tankClass)
	{
		return tankClass == TriAngle || tankClass == Booster || tankClass == Fighter;
	}

	static bool IsSmasherFamily(TankClass tankClass)
	{
		return tankClass == Smasher || tankClass == Spike || tankClass == Landmine || tankClass == AutoSmasher;
	}

	static bool HasRamOnlyUpgrades(TankClass tankClass)
	{
		return IsSmasherFamily(tankClass) && tankClass != AutoSmasher;
	}

	static int GetPeripheralTurretCount(TankClass tankClass)
	{
		return tankClass == Auto5 ? 5 : tankClass == Auto3 ? 3 : 0;
	}

	static bool CanCloak(TankClass tankClass)
	{
		return tankClass == Stalker || tankClass == Manager || tankClass == Landmine;
	}

	static bool UsesManualDrones(TankClass tankClass)
	{
		return tankClass == Overseer || tankClass == Overlord || tankClass == Manager || tankClass == Necromancer || tankClass == Battleship || tankClass == Factory;
	}

public:
	// 更新
	/// <summary>
	/// 毎フレームの処理を更新する。
	/// </summary>
	void Update(int currentLevel);

	// 現在1つ以上進化候補があるか
	/// <summary>
	/// 選択できる進化候補があるか判定する。
	/// </summary>
	bool HasAvailableEvolution() const;

	// 現在選択可能な進化先の数
	/// <summary>
	/// 選択できる進化候補の数を取得する。
	/// </summary>
	int GetAvailableEvolutionCount() const;

	// 現在選択可能な進化先を取得
	/// <summary>
	/// 指定した進化候補を取得する。
	/// </summary>
	TankClass GetAvailableEvolution(int index) const;

	// 指定したTankClassへ進化可能か
	/// <summary>
	/// 指定した戦車へ進化できるか判定する。
	/// </summary>
	bool CanEvolveTo(TankClass tankClass) const;

	// 進化
	/// <summary>
	/// 選択した戦車へ進化する。
	/// </summary>
	bool EvolveTo(TankClass tankClass);

	// 現在TankClass
	/// <summary>
	/// 現在の戦車の種類を取得する。
	/// </summary>
	TankClass GetCurrentClass() const
	{
		return m_currentClass;
	}

	const std::vector<TankClass>& GetHistory() const { return m_history; }

	// 強制TankClass変更
	/// <summary>
	/// 現在の戦車の種類を設定する。
	/// </summary>
	void SetCurrentClass(TankClass tankClass)
	{
		if (tankClass != m_currentClass)
			m_history.push_back(tankClass);
		m_currentClass = tankClass;

		m_evolutionSkipped = false;
	}

	// 現在Lv
	/// <summary>
	/// 現在のレベルを取得する。
	/// </summary>
	int GetCurrentLevel() const
	{
		return m_currentLevel;
	}

	/// <summary>無視して閉じた候補を、左上のホバー操作で再表示する。</summary>
	void ResumeEvolution()
	{
		m_evolutionSkipped = false;
	}

	/// <summary>候補を無視して閉じているか判定する。</summary>
	bool IsEvolutionSkipped() const
	{
		return m_evolutionSkipped;
	}

	/// <summary>進化候補を一時的に閉じる。</summary>
	void SkipEvolution()
	{
		m_evolutionSkipped = true;
	}

	// 旧コード互換
	/// <summary>
	/// 進化段階を取得する。
	/// </summary>
	EvolutionStage GetAvailableStage() const;

private:
	// 現在Class
	TankClass m_currentClass = Basic;
	std::vector<TankClass> m_history = {Basic};

	// 現在Lv
	int m_currentLevel = 1;

	// 進化UIを閉じているか
	bool m_evolutionSkipped = false;
};
