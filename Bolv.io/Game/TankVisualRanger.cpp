#include "stdafx.h"
#include "TankVisual.h"
#include "RangerSettings.h"

void TankVisual::UpdateRanger(const Vector3& modelPosition, const Vector3& direction)
{
	// 発射する砲身はAssassinと共通。根元の台形は装飾で、追加の弾は発射しない。
	UpdateAssassin();
	m_machineGunBarrelRender.SetPosition(modelPosition + direction * (RangerSettings::BASE_FORWARD * m_levelScale));
	m_machineGunBarrelRender.SetRotation(CreateBarrelRotation(direction * -1.0f));
	m_machineGunBarrelRender.SetScale(Vector3(RangerSettings::BASE_WIDTH * m_levelScale,
	                                          RangerSettings::BASE_WIDTH * m_levelScale,
	                                          RangerSettings::BASE_LENGTH * m_levelScale));
}

void TankVisual::RenderRanger(RenderContext& rc)
{
	m_machineGunBarrelRender.Draw(rc);
	RenderAssassin(rc);
}
