#include "stdafx.h"
#include "TankVisual.h"

namespace
{
	// Assassin
	// Sniperより細く、
	// さらに長い砲身。
	const float ASSASSIN_BARREL_WIDTH_SCALE = 0.84f;

	const float ASSASSIN_BARREL_LENGTH_SCALE = 1.32f;
	constexpr float STALKER_BARREL_WIDTH = 0.84f;
	constexpr float STALKER_BARREL_LENGTH = 1.50f;
	// 逆向きの台形の先端を、アサシンと共通の砲口位置に合わせる。
	constexpr float STALKER_BARREL_FORWARD = 96.0f;
} // namespace

// UpdateAssassin
void TankVisual::UpdateAssassin()
{
	const Vector3 assassinBarrelScale(ASSASSIN_BARREL_WIDTH_SCALE * m_levelScale,

	                                  ASSASSIN_BARREL_WIDTH_SCALE * m_levelScale,

	                                  ASSASSIN_BARREL_LENGTH_SCALE * m_levelScale);

	m_barrelRender1.SetScale(assassinBarrelScale);
}

void TankVisual::UpdateStalker(const Vector3& position, const Quaternion& bodyRotation, const Vector3& direction)
{
	m_stalkerBodyPosition = position;
	m_stalkerBodyRotation = bodyRotation;
	m_stalkerBarrelRotation = CreateBarrelRotation(direction * -1.0f);
	m_machineGunBarrelRender.SetPosition(position + direction * (STALKER_BARREL_FORWARD * m_levelScale));
	m_machineGunBarrelRender.SetRotation(m_stalkerBarrelRotation);
	m_machineGunBarrelRender.SetRecoilDirection(direction);
	m_machineGunBarrelRender.SetScale(Vector3(STALKER_BARREL_WIDTH, STALKER_BARREL_WIDTH, STALKER_BARREL_LENGTH) * m_levelScale);
}

void TankVisual::RenderStalkerFade(float opacity)
{
	const bool landmine = m_tankClass == PlayerEvolution::Landmine;
	ModelInitData data;
	data.m_fxFilePath = "Assets/shader/StalkerFade.fx";
	data.m_alphaBlendMode = AlphaBlendMode_Trans;
	data.m_isDepthWrite = false;
	data.m_colorBufferFormat[0] = DXGI_FORMAT_R16G16B16A16_FLOAT;
	data.m_expandConstantBuffer = &m_stalkerFadeParameters;
	data.m_expandConstantBufferSize = sizeof(m_stalkerFadeParameters);
	if (!m_stalkerFadeBody.IsInited())
	{
		data.m_tkmFilePath = "Assets/modelData/tank/TankBody.tkm";
		if (m_enemyColor)
			data.m_fxFilePath = "Assets/shader/EnemyStalkerFade.fx";
		m_stalkerFadeBody.Init(data);
		data.m_fxFilePath = "Assets/shader/StalkerFade.fx";
	}
	m_stalkerFadeParameters.x = opacity;
	m_stalkerFadeBody.UpdateWorldMatrix(m_stalkerBodyPosition, m_stalkerBodyRotation, Vector3::One * m_levelScale);
	if (landmine)
	{
		data.m_tkmFilePath = "Assets/modelData/tank/TankSmasherShell.tkm";
		for (int i = 0; i < 2; ++i)
		{
			auto& shell = m_landmineFadeShells[i];
			if (!shell.IsInited())
				shell.Init(data);
			shell.UpdateWorldMatrix(m_stalkerBodyPosition, m_landmineShellRotations[i], Vector3::One * m_levelScale);
		}
		g_renderingEngine->AddRenderObject(this);
		return;
	}
	if (!m_stalkerFadeBarrel.IsInited())
	{
		data.m_tkmFilePath = "Assets/modelData/tank/TankMachineGunBarrel.tkm";
		m_stalkerFadeBarrel.Init(data);
	}
	const bool manager = m_tankClass == PlayerEvolution::Manager;
	const Vector3 barrelPosition = manager ? m_managerSpawnerPosition : m_machineGunBarrelRender.GetVisualPosition();
	const Vector3 barrelScale = manager ? m_managerSpawnerScale :
	    Vector3(STALKER_BARREL_WIDTH, STALKER_BARREL_WIDTH, STALKER_BARREL_LENGTH) * m_levelScale;
	m_stalkerFadeBarrel.UpdateWorldMatrix(barrelPosition, m_stalkerBarrelRotation, barrelScale);
	g_renderingEngine->AddRenderObject(this);
}

void TankVisual::OnTlanslucentRender(RenderContext& rc)
{
	const Vector3 eye = g_camera3D->GetPosition();
	if (m_tankClass == PlayerEvolution::Landmine)
	{
		for (auto& shell : m_landmineFadeShells)
			shell.Draw(rc);
		m_stalkerFadeBody.Draw(rc);
		return;
	}
	const float bodyDistance = (m_stalkerBodyPosition - eye).LengthSq();
	const Vector3 barrelPosition = m_tankClass == PlayerEvolution::Manager
	    ? m_managerSpawnerPosition : m_machineGunBarrelRender.GetVisualPosition();
	const float barrelDistance = (barrelPosition - eye).LengthSq();
	if (barrelDistance > bodyDistance)
	{
		m_stalkerFadeBarrel.Draw(rc);
		m_stalkerFadeBody.Draw(rc);
	}
	else
	{
		m_stalkerFadeBody.Draw(rc);
		m_stalkerFadeBarrel.Draw(rc);
	}
}

void TankVisual::RenderAssassin(RenderContext& rc)
{
	m_barrelRender1.Draw(rc);
}
