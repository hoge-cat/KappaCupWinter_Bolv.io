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
	int ramChance = 0;
	switch (m_tankClass)
	{
	case PlayerEvolution::Booster: case PlayerEvolution::Annihilator: ramChance = 45; break;
	case PlayerEvolution::Destroyer: case PlayerEvolution::TriAngle: ramChance = 35; break;
	case PlayerEvolution::Hybrid: case PlayerEvolution::Fighter: ramChance = 25; break;
	case PlayerEvolution::PentaShot: case PlayerEvolution::Stalker:
	case PlayerEvolution::Manager: case PlayerEvolution::AutoSmasher: ramChance = 15; break;
	default: break;
	}
	if (std::uniform_int_distribution<int>(1, 100)(random) <= ramChance)
		m_buildType = Rammer;
	else if (m_buildType == Rammer)
		m_buildType = Balanced;
}
