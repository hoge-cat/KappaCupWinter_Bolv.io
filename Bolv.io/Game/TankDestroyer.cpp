#include "stdafx.h"
#include "TankVisual.h"
#include "TankWeapon.h"
#include "TankStatsFormula.h"

void TankVisual::UpdateDestroyerBarrel(const Vector3& modelPosition, const Vector3& direction)
{
		const float width = TankStatsFormula::DESTROYER_BARREL_WIDTH;
		m_barrelRender1.SetScale(Vector3(width, width, 1.0f) * m_levelScale);
		if (m_tankClass == PlayerEvolution::Hybrid)
		{
			UpdateHybridSpawner(modelPosition, direction);
		}
}

void TankWeapon::FireDestroyer(const Vector3& playerPosition, const Vector3& aimDirection)
{
		Fire(playerPosition, aimDirection, 0.0f, 0.0f, TankStatsFormula::DESTROYER_BULLET_SIZE);
}

TankWeapon::ProjectileModifiers TankWeapon::GetDestroyerProjectileModifiers()
{
	return {6.0f, 2.0f, 0.7f};
}
