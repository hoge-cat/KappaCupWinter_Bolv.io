#include "stdafx.h"
#include "TwinEvolution.h"

const TwinEvolution::Pattern& TwinEvolution::GetSpreadShotPattern()
{
	static const Barrel spread[] = {
	    {0, 0, 1.20f, 1.0f, 1.0f},     {-15, 0, 1.10f, 0.60f, 0.60f}, {15, 0, 1.10f, 0.60f, 0.60f},
	    {-30, 0, 1.05f, 0.60f, 0.60f}, {30, 0, 1.05f, 0.60f, 0.60f},  {-45, 0, 1.0f, 0.60f, 0.60f},
	    {45, 0, 1.0f, 0.60f, 0.60f},   {-60, 0, 0.95f, 0.60f, 0.60f}, {60, 0, 0.95f, 0.60f, 0.60f},
	    {-75, 0, 0.90f, 0.60f, 0.60f}, {75, 0, 0.90f, 0.60f, 0.60f}};
	static const Pattern spreadPattern = {spread, 11, 1.0f, 1.0f, 0.08f};
	return spreadPattern;
}
