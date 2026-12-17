#include "stdafx.h"
#include "TwinEvolution.h"
#include "TankWeapon.h"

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

void TankWeapon::FireSpreadShot(const Vector3& position, const Vector3& direction)
{
	const auto& pattern = TwinEvolution::GetSpreadShotPattern();
	for (int i = 0; i < pattern.count; ++i)
	{
		const auto& barrel = pattern.barrels[i];
		const float damageMultiplier = i == 0 ? 1.0f : 0.60f;
		Fire(position, direction, barrel.sideOffset, barrel.angle, barrel.bulletSize, barrel.length, damageMultiplier);
	}
}
