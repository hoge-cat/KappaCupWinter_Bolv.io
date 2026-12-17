#pragma once
#include "PlayerEvolution.h"

namespace HunterEvolution
{
	struct Barrel
	{
		float width;
		float length;
		float bulletSize;
	};

	struct Pattern
	{
		const Barrel* barrels;
		int count;
		float damage;
		float speed;
	};

	const Pattern& GetPredatorPattern();
	const Pattern& GetStreamlinerPattern();
	// 3発の間隔はBolv.ioの調整値。発射サイクル全体はWikiのtick表に合わせる。
	static constexpr float PREDATOR_SHOT_GAP = 0.08f;
	static constexpr int PREDATOR_RELOAD_TICKS[] = {45, 42, 38, 35, 32, 29, 27, 24};

	static inline const Pattern* Find(PlayerEvolution::TankClass tankClass)
	{
		switch (tankClass)
		{
		case PlayerEvolution::Predator:
			return &GetPredatorPattern();
		case PlayerEvolution::Streamliner:
			return &GetStreamlinerPattern();
		default:
			return nullptr;
		}
	}

	static inline float ShotInterval(PlayerEvolution::TankClass tankClass, int nextBarrel,
	                          int reloadLevel, float basicInterval)
	{
		if (tankClass == PlayerEvolution::Streamliner)
			return basicInterval / GetStreamlinerPattern().count;
		const float predatorCycle = PREDATOR_RELOAD_TICKS[reloadLevel] * 0.04f;
		return nextBarrel == 0 ? predatorCycle - (GetPredatorPattern().count - 1) * PREDATOR_SHOT_GAP : PREDATOR_SHOT_GAP;
	}
}
