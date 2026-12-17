#include "stdafx.h"
#include "HunterEvolution.h"

const HunterEvolution::Pattern& HunterEvolution::GetStreamlinerPattern()
{
	static constexpr Barrel StreamlinerBarrels[] = {
    {0.85f, 1.34f, 0.50f}, {0.85f, 1.19f, 0.50f}, {0.85f, 1.04f, 0.50f},
    {0.85f, 0.89f, 0.50f}, {0.85f, 0.74f, 0.50f}
};
	static constexpr Pattern Streamliner = {StreamlinerBarrels, 5, 0.20f, 1.25f};
	return Streamliner;
}
