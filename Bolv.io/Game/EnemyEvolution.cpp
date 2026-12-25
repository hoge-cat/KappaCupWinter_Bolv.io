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
	if (PlayerEvolution::IsSmasherFamily(m_tankClass))
		m_buildType = Rammer;
}
