#include "stdafx.h"
#include "TankVisual.h"
#include "TankWeapon.h"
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

TankWeapon::DroneDeployment TankWeapon::GetHybridDroneDeployment()
{
	return {1, 0.975f, 1.0f, 60.0f / 17.0f};
}

Vector3 TankWeapon::GetHybridDroneStandbyOffset(const Vector3& direction, int slot)
{
	const Vector3 rear = direction * -1.0f;
	const Vector3 side(rear.z, 0.0f, -rear.x);
	return rear * 86.0f + side * (slot == 0 ? -22.0f : 22.0f);
}
