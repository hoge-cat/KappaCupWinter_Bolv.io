#include "stdafx.h"
#include "EnemyEvolution.h"
#include <random>

void EnemyEvolution::Configure(int level, BuildType buildType)
{
	m_buildType = buildType;
	PlayerEvolution route;
	route.Update(level);
	static std::mt19937 random(std::random_device{}());

	// 体当たり型はLv30までTankで待ち、以後は同じ進化表から選ぶ。
	if (buildType == Rammer)
	{
		if (!route.EvolveTo(PlayerEvolution::Smasher))
		{
			m_tankClass = PlayerEvolution::Basic;
			return;
		}
	}

	for (;;)
	{
		std::vector<TankClass> candidates;
		const int available = route.GetAvailableEvolutionCount();
		for (int i = 0; i < available; ++i)
			candidates.push_back(route.GetAvailableEvolution(i));
		if (candidates.empty() ||
		    !route.EvolveTo(candidates[std::uniform_int_distribution<int>(0, static_cast<int>(candidates.size()) - 1)(random)]))
			break;
	}
	m_tankClass = route.GetCurrentClass();
	if (PlayerEvolution::HasRamOnlyUpgrades(m_tankClass))
	{
		m_buildType = Rammer;
		return;
	}

	// 同じ機体でも出現ごとに運用を選ぶ。進化経路の抽選とは独立。
	if (std::uniform_int_distribution<int>(1, 100)(random) <= RammerChance(m_tankClass))
		m_buildType = Rammer;
	else if (m_buildType == Rammer)
		m_buildType = Balanced;
}

int EnemyEvolution::RammerChance(TankClass tank)
{
	switch (tank)
	{
	case PlayerEvolution::Booster: case PlayerEvolution::Annihilator: return 45;
	case PlayerEvolution::Destroyer: case PlayerEvolution::TriAngle: return 35;
	case PlayerEvolution::Hybrid: case PlayerEvolution::Fighter: return 25;
	case PlayerEvolution::PentaShot: case PlayerEvolution::Stalker:
	case PlayerEvolution::Manager: case PlayerEvolution::AutoSmasher: return 15;
	default: return 0;
	}
}

void EnemyEvolution::ConfigureForInspection(TankClass tank, bool ram)
{
	m_tankClass = tank;
	m_buildType = PlayerEvolution::HasRamOnlyUpgrades(tank) || (ram && SupportsRammer(tank)) ? Rammer : Balanced;
}
