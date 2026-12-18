#include "stdafx.h"
#include "TankWeapon.h"

TankWeapon::DroneDeployment TankWeapon::GetOverseerDroneDeployment()
{
	return {2, 1.4f, 0.8f, 60.0f / 17.0f};
}

Vector3 TankWeapon::GetOverseerRepelDestination(const Vector3& position, const Vector3& focus,
                                               const Vector3& direction, float distance)
{
	Vector3 away = position - focus;
	away.y = 0.0f;
	if (away.LengthSq() > 0.0001f)
		away.Normalize();
	else
		away = direction * -1.0f;
	return position + away * distance;
}
