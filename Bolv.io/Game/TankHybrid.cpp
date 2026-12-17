#include "stdafx.h"
#include "TankVisual.h"
#include "TrapperSettings.h"

void TankVisual::UpdateHybridSpawner(const Vector3& modelPosition, const Vector3& direction)
{
	const Vector3 rear = direction * -1.0f;
	auto& spawner = m_droneSpawners[0];
	spawner.SetPosition(modelPosition + rear * (TrapperSettings::DRONE_SPAWNER_OFFSET * m_levelScale));
	spawner.SetRotation(CreateBarrelRotation(rear));
	const float width = TrapperSettings::DRONE_SPAWNER_WIDTH;
	spawner.SetScale(Vector3(width, width, TrapperSettings::DRONE_SPAWNER_LENGTH) * m_levelScale);
	spawner.Update();
}
