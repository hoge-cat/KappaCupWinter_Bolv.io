#include "stdafx.h"
#include "HunterEvolution.h"

const HunterEvolution::Pattern& HunterEvolution::GetPredatorPattern()
{
	static constexpr Barrel PredatorBarrels[] = {
    {0.66f, 1.42f, 0.58f}, {1.02f, 1.20f, 0.82f}, {1.47f, 0.98f, 1.06f}
};
	static constexpr Pattern Predator = {PredatorBarrels, 3, 0.75f, 1.40f};
	return Predator;
}

float HunterEvolution::GetPredatorShotInterval(int nextBarrel, int reloadLevel)
{
	constexpr float shotGap = 0.08f;
	constexpr int reloadTicks[] = {45, 42, 38, 35, 32, 29, 27, 24};
	const float cycle = (60.0f / 34.0f) * reloadTicks[reloadLevel] / reloadTicks[0];
	return nextBarrel == 0 ? cycle - (GetPredatorPattern().count - 1) * shotGap : shotGap;
}
