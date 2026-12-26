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
	auto weights = profiles[build];
	if (build == Build::Rammer && !PlayerEvolution::HasRamOnlyUpgrades(tankClass) && tankClass != PlayerEvolution::Basic)
	{
		using Class = PlayerEvolution;
		const bool usesRecoil = Class::UsesRearPropulsion(tankClass) || tankClass == Class::Destroyer ||
		    tankClass == Class::Hybrid || tankClass == Class::Annihilator || tankClass == Class::PentaShot;
		// Lv45で使い切れる配分から、出現レベルのポイント数だけ引く。
		weights = usesRecoil ? Weights{{5, 7, 7, 0, 0, 0, 7, 7}} : Weights{{7, 10, 9, 0, 0, 0, 0, 7}};
		if (!usesRecoil && tankClass != Class::AutoSmasher)
			weights = {{7, 7, 7, 2, 1, 1, 1, 7}};
		for (int point = 0; point < CalculateUpgradePointCount(); ++point)
		{
			std::discrete_distribution<int> choose(weights.begin(), weights.end());
			const auto stat = static_cast<Stats::StatType>(choose(random));
			m_stats.Upgrade(stat, tankClass == Class::AutoSmasher ? 10 : 7);
			--weights[stat];
		}
		return;
	}
	const int cap = PlayerEvolution::IsSmasherFamily(tankClass) ? 10 : 7;
	if (PlayerEvolution::UsesRearPropulsion(tankClass))
		weights = {{1, 3, 2, 4, 8, 8, 12, 10}};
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
