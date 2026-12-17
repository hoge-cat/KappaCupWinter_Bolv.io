#include "stdafx.h"
#include "TwinEvolution.h"

const TwinEvolution::Pattern& TwinEvolution::GetOctoTankPattern()
{
	static const Barrel octo[] = {{0, 0, 1.0f, 1.0f, 1.0f},   {45, 0, 1.0f, 1.0f, 1.0f},
	                              {90, 0, 1.0f, 1.0f, 1.0f},  {135, 0, 1.0f, 1.0f, 1.0f},
	                              {180, 0, 1.0f, 1.0f, 1.0f}, {225, 0, 1.0f, 1.0f, 1.0f},
	                              {270, 0, 1.0f, 1.0f, 1.0f}, {315, 0, 1.0f, 1.0f, 1.0f}};
	static const Pattern octoPattern = {octo, 8, 0.65f, 1.0f, 0.0f};
	return octoPattern;
}
