#include "stdafx.h"
#include "EnemyEvolution.h"
#include "EnemyLoadout.h"
#include <random>

void EnemyEvolution::Configure(int level, BuildType buildType)
{
	m_buildType = buildType;
	PlayerEvolution route;
	route.Update(level);
	static std::mt19937 random(std::random_device{}());

	// 体当たり型はLv30まで砲身を捨てる進化を待つ。
	if (buildType == Rammer)
	{
		if (route.CanEvolveTo(PlayerEvolution::Smasher))
			route.EvolveTo(PlayerEvolution::Smasher);
		if (route.CanEvolveTo(PlayerEvolution::Spike) && std::bernoulli_distribution(0.75)(random))
			route.EvolveTo(PlayerEvolution::Spike);
		m_tankClass = route.GetCurrentClass();
		return;
	}

	for (;;)
	{
		std::vector<TankClass> candidates;
		const int available = route.GetAvailableEvolutionCount();
		for (int i = 0; i < available; ++i)
		{
			const TankClass next = route.GetAvailableEvolution(i);
			if (next != PlayerEvolution::Smasher && EnemyLoadout::Supports(next))
				candidates.push_back(next);
		}
		if (candidates.empty() ||
		    !route.EvolveTo(candidates[std::uniform_int_distribution<int>(0, static_cast<int>(candidates.size()) - 1)(random)]))
			break;
	}
	m_tankClass = route.GetCurrentClass();
}
