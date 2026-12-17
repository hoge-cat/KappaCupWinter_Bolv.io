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
