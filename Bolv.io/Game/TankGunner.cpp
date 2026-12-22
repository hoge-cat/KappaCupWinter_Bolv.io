#include "stdafx.h"
#include "TankVisual.h"
#include "TankWeapon.h"
#include "GunnerSettings.h"
#include "TrapperSettings.h"
#include <cstdlib>

void TankVisual::UpdateGunnerBarrels(const Vector3& modelPosition, const Vector3& direction, const Vector3& right)
{
		const bool trapper = m_tankClass == PlayerEvolution::GunnerTrapper;
		const auto barrels = GetCoaxialBarrels();
		const int count = trapper ? GunnerSettings::TRAPPER_BARREL_COUNT : GunnerSettings::BARREL_COUNT;
		for (int i = 0; i < count; ++i)
		{
			const auto& layout = trapper ? GunnerSettings::TRAPPER_BARRELS[i] : GunnerSettings::BARRELS[i];
			barrels[i]->SetPosition(modelPosition + right * (layout.offset * m_levelScale));
			barrels[i]->SetScale(Vector3(layout.width, layout.width, layout.length) * m_levelScale);
		}
		if (trapper)
		{
			const Vector3 rear = direction * -1.0f;
			m_trapperBarrelRender.SetRotation(CreateBarrelRotation(rear));
			m_trapperBarrelRender.SetPosition(modelPosition + rear * (TrapperSettings::LAUNCHER_OFFSET * m_levelScale));
			m_trapperBarrelRender.SetScale(Vector3(GunnerSettings::REAR_LAUNCHER_WIDTH, GunnerSettings::REAR_LAUNCHER_WIDTH,
			    GunnerSettings::REAR_LAUNCHER_LENGTH) * m_levelScale);
		}
}

void TankWeapon::FireGunner(const Vector3& playerPosition, const Vector3& aimDirection, PlayerEvolution::TankClass tankClass)
{
		const bool trapper = tankClass == PlayerEvolution::GunnerTrapper;
		const int count = trapper ? GunnerSettings::TRAPPER_BARREL_COUNT : GunnerSettings::BARREL_COUNT;
		const int step = m_gunnerStep % count;
		const auto& barrel = trapper ? GunnerSettings::TRAPPER_BARRELS[step] : GunnerSettings::BARRELS[step];
		const float random01 = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
		const float spread = (2.0f * random01 - 1.0f) * GunnerSettings::SPREAD_DEGREES;
		Fire(playerPosition, aimDirection, barrel.offset, spread,
		     trapper ? GunnerSettings::TRAPPER_BULLET_SIZE : GunnerSettings::BULLET_SIZE, barrel.length,
		     1.0f, trapper ? GunnerSettings::TRAPPER_SHOT_RECOIL_MULTIPLIER : 1.0f);
		m_gunnerStep = (step + 1) % count;
}

TankWeapon::ProjectileModifiers TankWeapon::GetGunnerProjectileModifiers()
{
	return {GunnerSettings::BULLET_DAMAGE_MULTIPLIER, GunnerSettings::BULLET_PENETRATION_MULTIPLIER, GunnerSettings::BULLET_SPEED_MULTIPLIER};
}
