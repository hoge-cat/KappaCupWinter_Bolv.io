#include "stdafx.h"
#include "TankVisual.h"
#include <cmath>

void TankVisual::UpdateLandmineShell(const Vector3& modelPosition, const Vector3& shellScale, const Quaternion& shellRotation, float deltaTime)
{
	constexpr float LANDMINE_LOWER_ROTATION_SPEED = 135.0f;
	m_landmineShellRotations[0] = shellRotation;
	m_landmineLowerRotationDeg =
	    std::fmod(m_landmineLowerRotationDeg + LANDMINE_LOWER_ROTATION_SPEED * deltaTime, 360.0f);
	m_landmineShellRotations[1].SetRotationDeg(Vector3::AxisY, m_landmineLowerRotationDeg);
	m_landmineLowerShell.SetPosition(modelPosition);
	m_landmineLowerShell.SetScale(shellScale);
	m_landmineLowerShell.SetRotation(m_landmineShellRotations[1]);
	m_landmineLowerShell.Update();
}
