#include "stdafx.h"
#include "TwinEvolution.h"

const TwinEvolution::Pattern& TwinEvolution::GetPentaShotPattern()
{
	static const Barrel penta[] = {{0, 0, 1.20f, 1.0f, 1.0f},
	                               {-17.5f, 0, 1.10f, 1.0f, 1.0f},
	                               {17.5f, 0, 1.10f, 1.0f, 1.0f},
	                               {-35, 0, 1.0f, 1.0f, 1.0f},
	                               {35, 0, 1.0f, 1.0f, 1.0f}};
	static const Pattern pentaPattern = {penta, 5, 0.55f, 1.0f, 0.80f};
	return pentaPattern;
}
