#include "stdafx.h"
#include "PlayerEvolution.h"

namespace
{
	// 現在実装済みの進化候補一覧
	// この順番で進化UIへ表示される。
	const PlayerEvolution::TankClass EVOLUTION_CANDIDATES[] = {
	    // Lv15
	    PlayerEvolution::Twin, PlayerEvolution::Sniper, PlayerEvolution::MachineGun, PlayerEvolution::FlankGuard,

	    // Lv30
	    PlayerEvolution::TripleShot, PlayerEvolution::QuadTank, PlayerEvolution::TwinFlank, PlayerEvolution::Auto3, PlayerEvolution::TriAngle,

	    PlayerEvolution::Assassin, PlayerEvolution::Hunter, PlayerEvolution::Trapper, PlayerEvolution::Overseer,

	    PlayerEvolution::Smasher,

	    // Lv45
	    PlayerEvolution::Sprayer,

	    // Machine Gun系 Lv30
	    PlayerEvolution::Destroyer,

	    // Triple Shot系 Lv45
	    PlayerEvolution::Triplet, PlayerEvolution::PentaShot, PlayerEvolution::SpreadShot,

	    // Quad Tank系 Lv45
	    PlayerEvolution::OctoTank, PlayerEvolution::Auto5, PlayerEvolution::Booster, PlayerEvolution::Fighter, PlayerEvolution::Spike, PlayerEvolution::Landmine, PlayerEvolution::AutoSmasher,

	    // Twin Flank系 Lv45
	    PlayerEvolution::TripleTwin,

	    // Assassin系 Lv45
	    PlayerEvolution::Ranger, PlayerEvolution::Stalker,

	    // Hunter系 Lv45
	    PlayerEvolution::Predator, PlayerEvolution::Streamliner,

	    // Machine Gun系 Lv30
	    PlayerEvolution::Gunner,

	    // Gunner / Trapper系 Lv45
	    PlayerEvolution::GunnerTrapper, PlayerEvolution::MegaTrapper, PlayerEvolution::TriTrapper, PlayerEvolution::AutoTrapper,
	    PlayerEvolution::Overtrapper, PlayerEvolution::AutoGunner,

	    // Destroyer系 Lv45
	    PlayerEvolution::Annihilator, PlayerEvolution::Hybrid, PlayerEvolution::Skimmer, PlayerEvolution::Rocketeer, PlayerEvolution::Overlord, PlayerEvolution::Manager, PlayerEvolution::Necromancer, PlayerEvolution::Battleship, PlayerEvolution::Factory};

	const int EVOLUTION_CANDIDATE_COUNT = sizeof(EVOLUTION_CANDIDATES) / sizeof(EVOLUTION_CANDIDATES[0]);
} // namespace

// Update
void PlayerEvolution::Update(int currentLevel)
{
	if (currentLevel < 1)
	{
		currentLevel = 1;
	}

	if (currentLevel > 45)
		currentLevel = 45;
	// 毎レベルではなく、次の進化段階に到達した場合だけ自動で再表示する。
	// 手動の再表示はUI側の左上ホバーまたはYボタンから行う。
	if (currentLevel / 15 > m_currentLevel / 15)
		m_evolutionSkipped = false;
	m_currentLevel = currentLevel;
}

// HasAvailableEvolution
bool PlayerEvolution::HasAvailableEvolution() const
{
	if (m_evolutionSkipped)
	{
		return false;
	}

	return GetAvailableEvolutionCount() > 0;
}

// GetAvailableEvolutionCount
int PlayerEvolution::GetAvailableEvolutionCount() const
{
	if (m_evolutionSkipped)
	{
		return 0;
	}

	int count = 0;

	for (int i = 0; i < EVOLUTION_CANDIDATE_COUNT; ++i)
	{
		if (CanEvolveTo(EVOLUTION_CANDIDATES[i]))
		{
			++count;
		}
	}

	return count;
}

// GetAvailableEvolution
PlayerEvolution::TankClass PlayerEvolution::GetAvailableEvolution(int index) const
{
	if (index < 0)
	{
		return Basic;
	}

	int availableIndex = 0;

	for (int i = 0; i < EVOLUTION_CANDIDATE_COUNT; ++i)
	{
		const TankClass tankClass = EVOLUTION_CANDIDATES[i];

		if (!CanEvolveTo(tankClass))
		{
			continue;
		}

		if (availableIndex == index)
		{
			return tankClass;
		}

		++availableIndex;
	}

	return Basic;
}

// CanEvolveTo
bool PlayerEvolution::CanEvolveTo(TankClass tankClass) const
{
	// Basic
	if (m_currentClass == Basic)
	{
		// Lv15
		if (m_currentLevel >= 15)
		{
			if (tankClass == Twin ||

			    tankClass == Sniper ||

			    tankClass == MachineGun ||

			    tankClass == FlankGuard)
			{
				return true;
			}
		}

		// BasicのままLv30
		// Lv15候補を残しながら
		// Smasherを追加する。
		if (m_currentLevel >= 30 && tankClass == Smasher)
		{
			return true;
		}

		return false;
	}

	// Twin
	if (m_currentClass == Twin)
	{
		if (m_currentLevel >= 30)
		{
			if (tankClass == TripleShot ||

			    tankClass == QuadTank ||

			    tankClass == TwinFlank)
			{
				return true;
			}
		}

		return false;
	}

	// Sniper
	if (m_currentClass == Sniper)
	{
		if (m_currentLevel >= 30)
		{
			if (tankClass == Assassin ||

			    tankClass == Hunter ||

			    tankClass == Trapper || tankClass == Overseer)
			{
				return true;
			}
		}

		return false;
	}

	if (m_currentClass == Overseer)
		return m_currentLevel >= 45 && (tankClass == Overtrapper || tankClass == Overlord || tankClass == Manager || tankClass == Necromancer || tankClass == Battleship || tankClass == Factory);

	// Machine Gun
	if (m_currentClass == MachineGun)
	{
		// Lv30 : Destroyer / Gunner
		if (m_currentLevel >= 30 && (tankClass == Destroyer || tankClass == Gunner))
		{
			return true;
		}

		// Lv45 : Sprayer
		if (m_currentLevel >= 45 && tankClass == Sprayer)
		{
			return true;
		}

		return false;
	}

	if (m_currentClass == Gunner)
	{
		return m_currentLevel >= 45 && (tankClass == Streamliner || tankClass == GunnerTrapper || tankClass == AutoGunner);
	}

	// Flank Guard
	if (m_currentClass == FlankGuard)
	{
		if (m_currentLevel >= 30)
		{
			if (tankClass == QuadTank || tankClass == TwinFlank || tankClass == Auto3 || tankClass == TriAngle)
			{
				return true;
			}
		}

		return false;
	}

	if (m_currentClass == TriAngle)
		return m_currentLevel >= 45 && (tankClass == Booster || tankClass == Fighter);

	if (m_currentClass == Auto3)
		return m_currentLevel >= 45 && (tankClass == AutoGunner || tankClass == Auto5);

	// Triple Shot
	if (m_currentClass == TripleShot)
	{
		return m_currentLevel >= 45 && (tankClass == Triplet || tankClass == PentaShot || tankClass == SpreadShot);
	}

	// Quad Tank
	if (m_currentClass == QuadTank)
	{
		return m_currentLevel >= 45 && (tankClass == OctoTank || tankClass == Auto5);
	}

	// Twin Flank
	if (m_currentClass == TwinFlank)
	{
		return m_currentLevel >= 45 && (tankClass == TripleTwin || tankClass == Battleship);
	}

	// Assassin
	if (m_currentClass == Assassin)
	{
		return m_currentLevel >= 45 && (tankClass == Ranger || tankClass == Stalker);
	}

	// Hunter
	if (m_currentClass == Hunter)
	{
		return m_currentLevel >= 45 && (tankClass == Predator || tankClass == Streamliner);
	}

	// Trapper
	if (m_currentClass == Trapper)
	{
		return m_currentLevel >= 45 && (tankClass == GunnerTrapper || tankClass == MegaTrapper ||
		                               tankClass == TriTrapper || tankClass == AutoTrapper || tankClass == Overtrapper);
	}

	// Smasher
	if (m_currentClass == Smasher)
	{
		return m_currentLevel >= 45 && (tankClass == Spike || tankClass == Landmine || tankClass == AutoSmasher);
	}

	// Sprayer
	if (m_currentClass == Sprayer)
	{
		return false;
	}

	// Destroyer
	if (m_currentClass == Destroyer)
	{
		return m_currentLevel >= 45 && (tankClass == Annihilator || tankClass == Hybrid || tankClass == Skimmer || tankClass == Rocketeer);
	}

	return false;
}

// EvolveTo
bool PlayerEvolution::EvolveTo(TankClass tankClass)
{
	if (m_evolutionSkipped)
	{
		return false;
	}

	if (!CanEvolveTo(tankClass))
	{
		return false;
	}

	SetCurrentClass(tankClass);

	return true;
}

// GetAvailableStage
// 旧コード互換。
PlayerEvolution::EvolutionStage PlayerEvolution::GetAvailableStage() const
{
	if (!HasAvailableEvolution())
	{
		return None;
	}

	// Lv45
	if (m_currentLevel >= 45)
	{
		if (m_currentClass == MachineGun || m_currentClass == TripleShot || m_currentClass == QuadTank ||
		    m_currentClass == TwinFlank || m_currentClass == Assassin || m_currentClass == Hunter ||
		    m_currentClass == Gunner || m_currentClass == Trapper || m_currentClass == Destroyer ||
		    m_currentClass == Overseer || m_currentClass == Auto3 || m_currentClass == Smasher ||
		    m_currentClass == TriAngle)
		{
			return Level45;
		}
	}

	// Lv30
	if (m_currentLevel >= 30)
	{
		if (m_currentClass == Basic ||

		    m_currentClass == Twin ||

		    m_currentClass == Sniper ||

		    m_currentClass == FlankGuard || m_currentClass == MachineGun)
		{
			return Level30;
		}
	}

	// Lv15
	if (m_currentClass == Basic && m_currentLevel >= 15)
	{
		return Level15;
	}

	return None;
}
