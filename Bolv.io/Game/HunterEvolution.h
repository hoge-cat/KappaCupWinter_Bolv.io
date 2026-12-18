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
	float GetPredatorShotInterval(int nextBarrel, int reloadLevel);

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
		return GetPredatorShotInterval(nextBarrel, reloadLevel);
	}
}
