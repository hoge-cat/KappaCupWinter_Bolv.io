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
	if (!m_stalkerFadeBody.IsInited())
	{
		ModelInitData data;
		data.m_fxFilePath = "Assets/shader/StalkerFade.fx";
		data.m_tkmFilePath = "Assets/modelData/tank/TankBody.tkm";
		data.m_alphaBlendMode = AlphaBlendMode_Trans;
		data.m_isDepthWrite = false;
		data.m_colorBufferFormat[0] = DXGI_FORMAT_R16G16B16A16_FLOAT;
		data.m_expandConstantBuffer = &m_stalkerFadeParameters;
		data.m_expandConstantBufferSize = sizeof(m_stalkerFadeParameters);
		m_stalkerFadeBody.Init(data);
		data.m_tkmFilePath = "Assets/modelData/tank/TankMachineGunBarrel.tkm";
		m_stalkerFadeBarrel.Init(data);
	}
	m_stalkerFadeParameters.x = opacity;
	m_stalkerFadeBody.UpdateWorldMatrix(m_stalkerBodyPosition, m_stalkerBodyRotation, Vector3::One * m_levelScale);
	m_stalkerFadeBarrel.UpdateWorldMatrix(m_machineGunBarrelRender.GetVisualPosition(), m_stalkerBarrelRotation,
	    Vector3(STALKER_BARREL_WIDTH, STALKER_BARREL_WIDTH, STALKER_BARREL_LENGTH) * m_levelScale);
	g_renderingEngine->AddRenderObject(this);
}

void TankVisual::OnTlanslucentRender(RenderContext& rc)
{
	const Vector3 eye = g_camera3D->GetPosition();
	const float bodyDistance = (m_stalkerBodyPosition - eye).LengthSq();
	const float barrelDistance = (m_machineGunBarrelRender.GetVisualPosition() - eye).LengthSq();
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