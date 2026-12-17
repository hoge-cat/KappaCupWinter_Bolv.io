#include "stdafx.h"
#include "ArenaBounds.h"
#include "ShapeBox.h"
#include "Player.h"
#include "Bullet.h"
#include "TankVisual.h"
#include "TankWeapon.h"
#include "TrapperSettings.h"

void TankVisual::UpdateSquareTankSpawners(const Vector3& modelPosition, const Vector3& direction, bool factory)
{
		const Vector3 sideScale(TrapperSettings::NECROMANCER_SIDE_WIDTH, TrapperSettings::NECROMANCER_SIDE_HEIGHT,
		                        factory ? TrapperSettings::FACTORY_SPAWNER_LENGTH : TrapperSettings::NECROMANCER_SIDE_LENGTH);
		const float offset = factory ? TrapperSettings::FACTORY_SPAWNER_OFFSET : TrapperSettings::NECROMANCER_SIDE_OFFSET;
		for (int i = 0; i < (factory ? 1 : 2); ++i)
		{
			const Vector3 facing = factory ? direction : TrapperSettings::GetOverseerSpawnerDirection(direction, i);
			auto& side = m_necromancerSides[i];
			side.SetPosition(modelPosition + facing * (offset * m_levelScale));
			side.SetRotation(CreateBarrelRotation(facing));
			side.SetScale(sideScale * m_levelScale);
			side.Update();
		}
}

bool Bullet::TryConvertSquare(const ShapeBox& shape)
{
	const auto* player = FindGO<Player>("player");
	if (!player || player->GetHealth().IsDead() ||
	    player->GetEvolution().GetCurrentClass() != PlayerEvolution::Necromancer)
		return false;

	const auto& stats = player->GetStats();
	const int limit = TrapperSettings::GetNecromancerDroneLimit(stats.GetLevel(PlayerStats::Reload));
	bool occupied[TrapperSettings::NECROMANCER_MAX_DRONES] = {};
	QueryGOs<Bullet>("bullet", [&](Bullet* drone)
	{
		if (drone && drone->IsSquareDrone() && !drone->IsDead())
			occupied[drone->GetDroneSlot()] = true;
		return true;
	});
	for (int slot = 0; slot < limit; ++slot)
	{
		if (occupied[slot])
			continue;
		auto* drone = NewGO<Bullet>(0, "bullet");
		if (!drone)
			return false;

		const float scale = shape.GetRenderScale();
		const Vector3 origin = shape.GetCenter();
		Vector3 facing = origin - shape.GetRenderPosition();
		facing.y = 0.0f;
		facing.Normalize();
		const float damage = TankStatsFormula::GetBulletDamage(stats.GetLevel(PlayerStats::BulletDamage)) * 0.838f;
		// Public references differ by version. Keep square drones slightly weaker in Bolv.io.
		const float health = 0.85f * (400.0f + 300.0f * stats.GetLevel(PlayerStats::BulletPenetration));
		drone->Init(origin, facing, damage, stats.GetBulletSpeedValue() * 0.8f, health, damage * 100.0f, scale);
		drone->ConfigureDrone(slot, origin, true, true);
		return true;
	}
	return false;
}

// Start

void TankWeapon::GetNecromancerDroneCommandSlot(int slot, int& column, float& depth)
{
	column = slot % 8;
	depth = (slot / 8) * 45.0f;
}

int TankWeapon::GetNecromancerPatrolRingSize()
{
	return 12;
}
