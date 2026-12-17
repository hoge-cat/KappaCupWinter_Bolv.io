#include "stdafx.h"
#include "TwinEvolution.h"

const TwinEvolution::Pattern& TwinEvolution::GetTripleTwinPattern()
{
	static const Barrel tripleTwin[] = {{0, -11, 1.0f, 1.0f, 1.0f},   {0, 11, 1.0f, 1.0f, 1.0f},
	                                    {120, -11, 1.0f, 1.0f, 1.0f}, {120, 11, 1.0f, 1.0f, 1.0f},
	                                    {240, -11, 1.0f, 1.0f, 1.0f}, {240, 11, 1.0f, 1.0f, 1.0f}};
	static const Pattern tripleTwinPattern = {tripleTwin, 6, 0.60f, 0.90f, 0.0f};
	return tripleTwinPattern;
}
