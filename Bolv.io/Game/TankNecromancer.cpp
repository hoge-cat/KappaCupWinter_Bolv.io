#include "stdafx.h"
#include "TankVisual.h"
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
