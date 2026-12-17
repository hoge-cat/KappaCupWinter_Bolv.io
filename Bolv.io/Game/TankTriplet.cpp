#include "stdafx.h"
#include "TwinEvolution.h"

const TwinEvolution::Pattern& TwinEvolution::GetTripletPattern()
{
	static const Barrel triplet[] = {
	    {0, 0, 1.20f, 0.75f, 1.0f}, {0, -16, 1.05f, 0.75f, 1.0f}, {0, 16, 1.05f, 0.75f, 1.0f}};
	static const Pattern tripletPattern = {triplet, 3, 0.60f, 0.70f, 0.30f};
	return tripletPattern;
}
