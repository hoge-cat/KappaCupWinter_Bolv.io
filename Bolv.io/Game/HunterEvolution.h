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

	// From the tip of the narrow inner barrel to the widest outer barrel.
	static constexpr Barrel PredatorBarrels[] = {
	    {0.66f, 1.42f, 0.58f}, {1.02f, 1.20f, 0.82f}, {1.47f, 0.98f, 1.06f}
	};
	static constexpr Barrel StreamlinerBarrels[] = {
	    {0.85f, 1.34f, 0.50f}, {0.85f, 1.19f, 0.50f}, {0.85f, 1.04f, 0.50f},
	    {0.85f, 0.89f, 0.50f}, {0.85f, 0.74f, 0.50f}
	};

	struct Pattern
	{
		const Barrel* barrels;
		int count;
		float damage;
		float speed;
	};

	// Diep.ioの砲身構成と射撃の特徴を、Bolv.io用の倍率・間隔に調整。
	static constexpr Pattern Predator = {PredatorBarrels, 3, 0.75f, 1.40f};
	static constexpr Pattern Streamliner = {StreamlinerBarrels, 5, 0.20f, 1.25f};
	// 3発の間隔はBolv.ioの調整値。発射サイクル全体はWikiのtick表に合わせる。
	static constexpr float PREDATOR_SHOT_GAP = 0.08f;
	static constexpr int PREDATOR_RELOAD_TICKS[] = {45, 42, 38, 35, 32, 29, 27, 24};

	static inline const Pattern* Find(PlayerEvolution::TankClass tankClass)
	{
		switch (tankClass)
		{
		case PlayerEvolution::Predator:
			return &Predator;
		case PlayerEvolution::Streamliner:
			return &Streamliner;
		default:
			return nullptr;
		}
	}

	static inline float ShotInterval(PlayerEvolution::TankClass tankClass, int nextBarrel,
	                          int reloadLevel, float basicInterval)
	{
		if (tankClass == PlayerEvolution::Streamliner)
			return basicInterval / Streamliner.count;
		const float predatorCycle = PREDATOR_RELOAD_TICKS[reloadLevel] * 0.04f;
		return nextBarrel == 0 ? predatorCycle - (Predator.count - 1) * PREDATOR_SHOT_GAP : PREDATOR_SHOT_GAP;
	}
}
