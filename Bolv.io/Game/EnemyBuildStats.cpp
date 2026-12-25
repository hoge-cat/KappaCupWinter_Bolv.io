#include "stdafx.h"
#include "Enemy.h"
#include <array>
#include <random>

void Enemy::BuildStats()
{
	using Build = EnemyEvolution;
	using Stats = EnemyStats;
	using Weights = std::array<double, Stats::StatCount>;
	// 回復、HP、体当たり、弾速、貫通、威力、連射、移動。
	static constexpr Weights profiles[] = {
		{{3, 5, 2, 4, 4, 5, 5, 4}},
		{{1, 3, 1, 3, 6, 6, 9, 4}},
		{{1, 3, 1, 9, 6, 8, 3, 3}},
		{{1, 2, 1, 4, 5, 7, 10, 5}},
		{{3, 4, 2, 4, 4, 5, 6, 10}},
		{{4, 8, 9, 0, 0, 0, 0, 10}},
	};

	static std::mt19937 random(std::random_device{}());
	std::uniform_real_distribution<double> variation(0.60, 1.40);
	const auto build = m_evolution.GetBuildType();
	const auto tankClass = m_evolution.GetTankClass();
	auto weights = tankClass == PlayerEvolution::AutoSmasher ? profiles[Build::Balanced] : profiles[build];
	const int cap = PlayerEvolution::IsSmasherFamily(tankClass) ? 10 : 7;
	for (double& weight : weights)
		weight *= variation(random);

	for (int point = 0; point < CalculateUpgradePointCount(); ++point)
	{
		std::discrete_distribution<int> choose(weights.begin(), weights.end());
		const auto stat = static_cast<Stats::StatType>(choose(random));
		m_stats.Upgrade(stat, cap);
		if (m_stats.GetLevel(stat) >= cap)
			weights[stat] = 0;
	}
}
