#include "stdafx.h"
#include "TankVisual.h"
#include "system/system.h"
#include <cmath>

namespace
{
	// Smasher
	// 外装の回転速度。
	// 1秒間に90度回転する。
	const float SMASHER_ROTATION_SPEED = 90.0f;
	const float SPIKE_ROTATION_SPEED = 180.0f;
	constexpr float LANDMINE_LOWER_ROTATION_SPEED = 135.0f;
} // namespace

// UpdateSmasher
void TankVisual::UpdateSmasher(const Vector3& modelPosition)
{
	const bool spike = m_tankClass == PlayerEvolution::Spike;
	const bool landmine = m_tankClass == PlayerEvolution::Landmine;
	auto& shell = spike ? m_spikeShellRender : m_smasherShellRender;
	// 位置
	shell.SetPosition(modelPosition);

	// サイズ
	const Vector3 shellScale(m_levelScale, m_levelScale, m_levelScale);

	shell.SetScale(shellScale);

	// 自動回転
	const float deltaTime = g_gameTime->GetFrameDeltaTime();

	m_smasherRotationDeg += (spike ? SPIKE_ROTATION_SPEED : SMASHER_ROTATION_SPEED) * deltaTime;

	if (m_smasherRotationDeg >= 360.0f)
	{
		m_smasherRotationDeg -= 360.0f;
	}

	Quaternion shellRotation;

	shellRotation.SetRotationDeg(Vector3::AxisY, m_smasherRotationDeg);

	shell.SetRotation(shellRotation);
	shell.Update();
	if (landmine)
	{
		m_landmineShellRotations[0] = shellRotation;
		m_landmineLowerRotationDeg =
		    std::fmod(m_landmineLowerRotationDeg + LANDMINE_LOWER_ROTATION_SPEED * deltaTime, 360.0f);
		m_landmineShellRotations[1].SetRotationDeg(Vector3::AxisY, m_landmineLowerRotationDeg);
		m_landmineLowerShell.SetPosition(modelPosition);
		m_landmineLowerShell.SetScale(shellScale);
		m_landmineLowerShell.SetRotation(m_landmineShellRotations[1]);
		m_landmineLowerShell.Update();
	}
}

// RenderSmasher
void TankVisual::RenderSmasher(RenderContext& rc)
{
	auto& shell = m_tankClass == PlayerEvolution::Spike ? m_spikeShellRender : m_smasherShellRender;
	shell.Draw(rc);
	if (m_tankClass == PlayerEvolution::Landmine)
		m_landmineLowerShell.Draw(rc);
}
