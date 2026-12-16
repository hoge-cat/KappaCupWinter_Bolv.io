#include "stdafx.h"
#include "TankVisual.h"
#include "TwinEvolution.h"
#include "HunterEvolution.h"
#include "GunnerSettings.h"
#include "TankStatsFormula.h"
#include "TrapperSettings.h"

#include <cmath>

void TankVisual::RecoilBarrelRender::SetPosition(const Vector3& position)
{
	m_restPosition = position;
	ApplyRecoil();
}

void TankVisual::RecoilBarrelRender::SetRotation(const Quaternion& rotation)
{
	ModelRender::SetRotation(rotation);
	m_forward = Vector3(0.0f, 0.0f, -1.0f);
	rotation.Apply(m_forward);
	m_forward.Normalize();
	ApplyRecoil();
}

void TankVisual::RecoilBarrelRender::SetRecoilDirection(const Vector3& direction)
{
	m_forward = direction;
	ApplyRecoil();
}

Vector3 TankVisual::RecoilBarrelRender::GetVisualPosition() const
{
	const float phase = m_recoilTime / 0.14f;
	return m_restPosition - m_forward * (m_recoilDistance * phase * phase);
}

void TankVisual::RecoilBarrelRender::ApplyRecoil()
{
	ModelRender::SetPosition(GetVisualPosition());
}

void TankVisual::RecoilBarrelRender::Kick(float distance)
{
	// A new shot resets the kick instead of accumulating displacement.
	m_recoilTime = 0.14f;
	m_recoilDistance = distance;
	ApplyRecoil();
	ModelRender::Update();
}

void TankVisual::RecoilBarrelRender::AdvanceRecoil(float deltaTime)
{
	m_recoilTime -= deltaTime;
	if (m_recoilTime < 0.0f)
	{
		m_recoilTime = 0.0f;
	}
	ApplyRecoil();
}

void TankVisual::RecoilBarrelRender::ResetRecoil()
{
	m_recoilTime = 0.0f;
	m_recoilDistance = 0.0f;
	ApplyRecoil();
}

std::array<TankVisual::RecoilBarrelRender*, 22> TankVisual::GetBarrels()
{
	return {{&m_barrelRender1, &m_barrelRender2, &m_barrelRender3, &m_barrelRender4, &m_barrelRender5,
	         &m_machineGunBarrelRender, &m_trapperBarrelRender, &m_twinEvolutionBarrels[0], &m_twinEvolutionBarrels[1],
	         &m_twinEvolutionBarrels[2], &m_twinEvolutionBarrels[3], &m_twinEvolutionBarrels[4],
	         &m_twinEvolutionBarrels[5], &m_twinEvolutionBarrels[6], &m_twinEvolutionBarrels[7],
	         &m_twinEvolutionBarrels[8], &m_twinEvolutionBarrels[9], &m_twinEvolutionBarrels[10],
	         &m_triTrapperSideBarrels[0], &m_triTrapperSideBarrels[1], &m_annihilatorBarrel, &m_rocketeerBarrel}};
}

void TankVisual::ResetRecoil()
{
	for (auto* barrel : GetBarrels())
	{
		barrel->ResetRecoil();
	}
}

void TankVisual::OnShotFired(const Vector3& muzzlePosition, const Vector3& direction, float bulletSizeMultiplier)
{
	if (const auto* pattern = HunterEvolution::Find(m_tankClass))
	{
		if (m_tankClass == PlayerEvolution::Streamliner)
			return;
		const auto barrels = GetCoaxialBarrels();
		const Vector3 offset = muzzlePosition - barrels[0]->GetRestPosition();
		const float distance = (offset.x * direction.x + offset.z * direction.z) / m_levelScale;
		int selected = 0;
		float nearest = 1.0e30f;
		for (int i = 0; i < pattern->count; ++i)
		{
			const float difference = std::fabs(distance - (50.0f * pattern->barrels[i].length + 6.0f * bulletSizeMultiplier));
			if (difference < nearest)
			{
				nearest = difference;
				selected = i;
			}
		}
		barrels[selected]->Kick(1.6f * m_levelScale);
		return;
	}
	auto barrels = GetBarrels();
	int count = 1;
	switch (m_tankClass)
	{
	case PlayerEvolution::AutoSmasher:
	case PlayerEvolution::Landmine:
	case PlayerEvolution::Spike:
	case PlayerEvolution::Smasher:
		return;
	case PlayerEvolution::Annihilator:
		barrels[0] = &m_annihilatorBarrel;
		break;
	case PlayerEvolution::Stalker:
	case PlayerEvolution::MachineGun:
		barrels[0] = &m_machineGunBarrelRender;
		break;
	case PlayerEvolution::GunnerTrapper:
		barrels[2] = &m_trapperBarrelRender;
		count = 3;
		break;
	case PlayerEvolution::TriTrapper:
		barrels[0] = &m_trapperBarrelRender;
		barrels[1] = &m_triTrapperSideBarrels[0];
		barrels[2] = &m_triTrapperSideBarrels[1];
		count = 3;
		break;
	case PlayerEvolution::Overtrapper:
	case PlayerEvolution::AutoTrapper:
	case PlayerEvolution::MegaTrapper:
	case PlayerEvolution::Trapper:
		barrels[0] = &m_trapperBarrelRender;
		break;
	case PlayerEvolution::Rocketeer:
		m_rocketeerBarrel.Kick(1.5f * m_levelScale);
		return;
	case PlayerEvolution::Skimmer:
		m_barrelRender1.Kick(1.5f * m_levelScale);
		m_barrelRender2.Kick(1.5f * m_levelScale);
		return;
	case PlayerEvolution::Hunter:
		barrels[0] = bulletSizeMultiplier < 1.0f ? &m_barrelRender2 : &m_barrelRender1;
		break;
	case PlayerEvolution::Twin:
	case PlayerEvolution::FlankGuard:
		count = 2;
		break;
	case PlayerEvolution::Fighter:
	case PlayerEvolution::Booster:
		count = 5;
		break;
	case PlayerEvolution::TriAngle:
	case PlayerEvolution::TripleShot:
		count = 3;
		break;
	case PlayerEvolution::AutoGunner:
	case PlayerEvolution::Gunner:
	case PlayerEvolution::QuadTank:
	case PlayerEvolution::TwinFlank:
		count = 4;
		break;
	case PlayerEvolution::Sprayer:
		barrels[0] = bulletSizeMultiplier < 1.0f ? &m_barrelRender1 : &m_machineGunBarrelRender;
		break;
	default:
		break;
	}

	if (const auto* pattern = TwinEvolution::Find(m_tankClass))
	{
		count = pattern->count;
		for (int i = 0; i < count; ++i)
			barrels[i] = &m_twinEvolutionBarrels[i];
	}

	// Match the actual shot to the rendered barrel by facing and lateral offset.
	RecoilBarrelRender* selected = barrels[0];
	float bestScore = 1.0e30f;
	for (int i = 0; i < count; ++i)
	{
		const Vector3& forward = barrels[i]->GetForward();
		const float alignment = forward.x * direction.x + forward.z * direction.z;
		const Vector3 offset = muzzlePosition - barrels[i]->GetRestPosition();
		const float lateral = offset.x * forward.z - offset.z * forward.x;
		const float score = (1.0f - alignment) * 10000.0f + lateral * lateral;
		if (score < bestScore)
		{
			bestScore = score;
			selected = barrels[i];
		}
	}
	selected->Kick(5.0f * m_levelScale);
}

namespace
{
	const float PI = 3.14159265f;
}

// Init
void TankVisual::Init()
{
	// 本体
	m_bodyRender.Init("Assets/modelData/tank/TankBody.tkm");
	m_necromancerBody.Init("Assets/modelData/shape/ShapeBox.tkm", nullptr, 0, enModelUpAxisY, false, 1, true,
	                       "Assets/shader/preProcess/DroneSurface.fx");
	for (auto& side : m_necromancerSides)
		side.Init("Assets/modelData/tank/BattleshipSpawner.tkm", nullptr, 0, enModelUpAxisY, false, 1, true,
		          "Assets/shader/preProcess/NecromancerSideSurface.fx");

	// 通常砲身
	m_barrelRender1.Init("Assets/modelData/tank/TankBarrel.tkm");

	m_barrelRender2.Init("Assets/modelData/tank/TankBarrel.tkm");

	m_barrelRender3.Init("Assets/modelData/tank/TankBarrel.tkm");

	m_barrelRender4.Init("Assets/modelData/tank/TankBarrel.tkm");

	m_barrelRender5.Init("Assets/modelData/tank/TankBarrel.tkm");

	// Machine Gun用
	m_machineGunBarrelRender.Init("Assets/modelData/tank/TankMachineGunBarrel.tkm");

	// Trapper専用砲身
	for (auto& base : m_peripheralTurretBases)
		base.Init("Assets/modelData/tank/TankBody.tkm", nullptr, 0, enModelUpAxisZ, false, 1, true,
		          "Assets/shader/preProcess/NecromancerSideSurface.fx");
	m_autoTurretBase.Init("Assets/modelData/boss/DefenderTurret.tkm", nullptr, 0, enModelUpAxisY);
	m_autoTurretBarrel.Init("Assets/modelData/tank/TankBarrel.tkm");
	m_trapperBarrelRender.Init("Assets/modelData/tank/TankTrapperBarrel.tkm");
	for (auto& barrel : m_triTrapperSideBarrels)
		barrel.Init("Assets/modelData/tank/TankTrapperBarrel.tkm");
	for (auto& spawner : m_battleshipSpawners)
		spawner.Init("Assets/modelData/tank/BattleshipSpawner.tkm", nullptr, 0, enModelUpAxisY, false, 1, true,
		             "Assets/shader/preProcess/NecromancerSideSurface.fx");
	for (auto& spawner : m_droneSpawners)
		spawner.Init("Assets/modelData/tank/TankMachineGunBarrel.tkm");

	for (auto& barrel : m_twinEvolutionBarrels)
	{
		barrel.Init("Assets/modelData/tank/TankBarrel.tkm");
	}

	// Smasher
	m_smasherShellRender.Init("Assets/modelData/tank/TankSmasherShell.tkm");
	m_landmineLowerShell.Init("Assets/modelData/tank/TankSmasherShell.tkm");
	m_spikeShellRender.Init("Assets/modelData/tank/TankSpikeShell.tkm");
}

// SetLevelScale
void TankVisual::SetLevelScale(float scale)
{
	m_levelScale = scale;
}

// CreateBarrelRotation
Quaternion TankVisual::CreateBarrelRotation(const Vector3& inputDirection, bool allowPitch)
{
	Vector3 direction = inputDirection;
	if (!allowPitch)
		direction.y = 0.0f;

	const float directionLengthSquared = direction.LengthSq();

	if (directionLengthSquared <= 0.0001f)
	{
		direction = Vector3(0.0f, 0.0f, 1.0f);
	}
	else
	{
		direction.Normalize();
	}

	// モデルの基準前方向
	const Vector3 modelForward(0.0f, 0.0f, -1.0f);

	// 回転軸
	Vector3 rotationAxis;

	rotationAxis.Cross(modelForward, direction);

	const float axisLength =
	    std::sqrt(rotationAxis.x * rotationAxis.x + rotationAxis.y * rotationAxis.y + rotationAxis.z * rotationAxis.z);

	Quaternion rotation = Quaternion::Identity;

	if (axisLength > 0.0001f)
	{
		rotationAxis.Normalize();

		const float angle = std::atan2(axisLength, -direction.z);

		rotation.SetRotationDeg(rotationAxis, angle * 180.0f / PI);
	}
	else if (direction.z > 0.0f)
	{
		rotation.SetRotationDeg(Vector3::AxisY, 180.0f);
	}

	return rotation;
}

// Update
void TankVisual::Update(const Vector3& position, const Vector3& aimDirection)
{
	for (auto* barrel : GetBarrels())
	{
		barrel->AdvanceRecoil(g_gameTime->GetFrameDeltaTime());
	}

	// 戦車中央位置
	Vector3 modelPosition = position;

	modelPosition.y += 30.0f * m_levelScale;

	m_bodyRender.SetPosition(modelPosition);

	// 本体サイズ
	const Vector3 bodyScale(m_levelScale, m_levelScale, m_levelScale);

	m_bodyRender.SetScale(bodyScale);

	// 照準方向
	Vector3 direction = aimDirection;

	direction.y = 0.0f;

	const float directionLengthSquared = direction.x * direction.x + direction.z * direction.z;

	if (directionLengthSquared <= 0.0001f)
	{
		direction = Vector3(0.0f, 0.0f, 1.0f);
	}
	else
	{
		direction.Normalize();
	}

	// 右方向
	Vector3 right(direction.z, 0.0f, -direction.x);

	right.Normalize();

	// 本体回転
	const float yaw = std::atan2(direction.x, direction.z);

	Quaternion bodyRotation;

	bodyRotation.SetRotationDeg(Vector3::AxisY, yaw * 180.0f / PI + 180.0f);

	m_bodyRender.SetRotation(bodyRotation);
	if (m_tankClass == PlayerEvolution::Necromancer || m_tankClass == PlayerEvolution::Factory)
	{
		const float width = TrapperSettings::NECROMANCER_BODY_SCALE;
		m_necromancerBody.SetPosition(modelPosition + direction * (15.0f * width * m_levelScale));
		m_necromancerBody.SetRotation(bodyRotation);
		m_necromancerBody.SetScale(Vector3(width, 1.7f, width) * m_levelScale);
		m_necromancerBody.Update();
	}

	// 共通砲身回転
	const Quaternion forwardRotation = CreateBarrelRotation(direction);

	// デフォルト位置
	const Vector3 normalBarrelScale(m_levelScale, m_levelScale, m_levelScale);

	m_barrelRender1.SetPosition(modelPosition);

	m_barrelRender2.SetPosition(modelPosition);

	m_barrelRender3.SetPosition(modelPosition);

	m_barrelRender4.SetPosition(modelPosition);

	m_barrelRender5.SetPosition(modelPosition);

	m_machineGunBarrelRender.SetPosition(modelPosition);

	m_trapperBarrelRender.SetPosition(modelPosition);

	// デフォルトサイズ
	m_barrelRender1.SetScale(normalBarrelScale);

	m_barrelRender2.SetScale(normalBarrelScale);

	m_barrelRender3.SetScale(normalBarrelScale);

	m_barrelRender4.SetScale(normalBarrelScale);

	m_barrelRender5.SetScale(normalBarrelScale);

	m_machineGunBarrelRender.SetScale(normalBarrelScale);

	m_trapperBarrelRender.SetScale(normalBarrelScale);

	// デフォルト回転
	m_barrelRender1.SetRotation(forwardRotation);

	m_barrelRender2.SetRotation(forwardRotation);

	m_barrelRender3.SetRotation(forwardRotation);

	m_barrelRender4.SetRotation(forwardRotation);

	m_barrelRender5.SetRotation(forwardRotation);

	m_machineGunBarrelRender.SetRotation(forwardRotation);

	m_trapperBarrelRender.SetRotation(forwardRotation);

	if (TwinEvolution::Find(m_tankClass) != nullptr)
	{
		UpdateTwinEvolution(modelPosition, direction);
	}
	else if (m_tankClass == PlayerEvolution::Basic)
	{
		UpdateBasic();
	}

	// Twin
	else if (m_tankClass == PlayerEvolution::Twin)
	{
		UpdateTwin(modelPosition, right);
	}

	// Triple Shot
	else if (m_tankClass == PlayerEvolution::TripleShot)
	{
		UpdateTripleShot(direction);
	}

	// Quad Tank
	else if (m_tankClass == PlayerEvolution::QuadTank)
	{
		UpdateQuadTank(direction);
	}

	// Twin Flank
	else if (m_tankClass == PlayerEvolution::TwinFlank)
	{
		UpdateTwinFlank(modelPosition, direction, right);
	}

	// Sniper
	else if (m_tankClass == PlayerEvolution::Sniper)
	{
		UpdateSniper();
	}

	else if (m_tankClass == PlayerEvolution::Stalker)
	{
		UpdateStalker(modelPosition, bodyRotation, direction);
	}
	else if (m_tankClass == PlayerEvolution::Ranger)
	{
		UpdateRanger(modelPosition, direction);
	}

	// Assassin
	else if (m_tankClass == PlayerEvolution::Assassin)
	{
		UpdateAssassin();
	}

	else if (HunterEvolution::Find(m_tankClass))
	{
		UpdateHunterEvolution(modelPosition, direction);
	}

	// Hunter
	else if (m_tankClass == PlayerEvolution::Hunter)
	{
		UpdateHunter(modelPosition, right);
	}

	// Trapper
	else if (m_tankClass == PlayerEvolution::Trapper || m_tankClass == PlayerEvolution::MegaTrapper ||
	         m_tankClass == PlayerEvolution::TriTrapper || m_tankClass == PlayerEvolution::AutoTrapper ||
	         m_tankClass == PlayerEvolution::Overtrapper || PlayerEvolution::UsesManualDrones(m_tankClass))
	{
		if (m_tankClass == PlayerEvolution::Manager)
		{
			m_stalkerBodyPosition = modelPosition;
			m_stalkerBodyRotation = bodyRotation;
		}
		UpdateTrapper(modelPosition, direction);
	}

	else if (m_tankClass == PlayerEvolution::Gunner || m_tankClass == PlayerEvolution::AutoGunner ||
	         m_tankClass == PlayerEvolution::GunnerTrapper)
	{
		const bool trapper = m_tankClass == PlayerEvolution::GunnerTrapper;
		const auto barrels = GetCoaxialBarrels();
		const int count = trapper ? GunnerSettings::TRAPPER_BARREL_COUNT : GunnerSettings::BARREL_COUNT;
		for (int i = 0; i < count; ++i)
		{
			const auto& layout = trapper ? GunnerSettings::TRAPPER_BARRELS[i] : GunnerSettings::BARRELS[i];
			barrels[i]->SetPosition(modelPosition + right * (layout.offset * m_levelScale));
			barrels[i]->SetScale(Vector3(layout.width, layout.width, layout.length) * m_levelScale);
		}
		if (trapper)
		{
			const Vector3 rear = direction * -1.0f;
			m_trapperBarrelRender.SetRotation(CreateBarrelRotation(rear));
			m_trapperBarrelRender.SetPosition(modelPosition + rear * (TrapperSettings::LAUNCHER_OFFSET * m_levelScale));
			m_trapperBarrelRender.SetScale(Vector3(GunnerSettings::REAR_LAUNCHER_WIDTH, GunnerSettings::REAR_LAUNCHER_WIDTH,
			    GunnerSettings::REAR_LAUNCHER_LENGTH) * m_levelScale);
		}
	}

	// Machine Gun
	else if (m_tankClass == PlayerEvolution::MachineGun)
	{
		UpdateMachineGun();
	}

	else if (m_tankClass == PlayerEvolution::Annihilator)
	{
		if (!m_annihilatorBody.GetModel().IsInited())
		{
			m_annihilatorBody.Init("Assets/modelData/tank/TankAnnihilatorBody.tkm");
			m_annihilatorBarrel.Init("Assets/modelData/tank/TankAnnihilatorBarrel.tkm");
		}
		m_annihilatorBody.SetPosition(modelPosition);
		m_annihilatorBody.SetRotation(bodyRotation);
		m_annihilatorBody.SetScale(bodyScale);
		m_annihilatorBody.Update();
		m_annihilatorBarrel.SetPosition(modelPosition);
		m_annihilatorBarrel.SetRotation(forwardRotation);
		m_annihilatorBarrel.SetScale(normalBarrelScale);
		m_annihilatorBarrel.Update();
	}
	else if (m_tankClass == PlayerEvolution::Rocketeer)
	{
		if (!m_rocketeerBarrel.GetModel().IsInited())
			m_rocketeerBarrel.Init("Assets/modelData/tank/TankRocketeerBarrel.tkm");
		m_rocketeerBarrel.SetPosition(modelPosition);
		m_rocketeerBarrel.SetRotation(forwardRotation);
		m_rocketeerBarrel.SetScale(normalBarrelScale);
		m_rocketeerBarrel.Update();
	}
	else if (m_tankClass == PlayerEvolution::Skimmer)
	{
		const float outerWidth = TankStatsFormula::SKIMMER_OUTER_WIDTH;
		const float innerWidth = TankStatsFormula::SKIMMER_INNER_WIDTH;
		m_barrelRender1.SetScale(Vector3(outerWidth, outerWidth, TankStatsFormula::SKIMMER_OUTER_LENGTH) * m_levelScale);
		m_barrelRender2.SetScale(Vector3(innerWidth, innerWidth, TankStatsFormula::SKIMMER_INNER_LENGTH) * m_levelScale);
	}
	else if (m_tankClass == PlayerEvolution::Destroyer || m_tankClass == PlayerEvolution::Hybrid)
	{
		const float width = TankStatsFormula::DESTROYER_BARREL_WIDTH;
		m_barrelRender1.SetScale(Vector3(width, width, 1.0f) * m_levelScale);
		if (m_tankClass == PlayerEvolution::Hybrid)
		{
			const Vector3 rear = direction * -1.0f;
			auto& spawner = m_droneSpawners[0];
			spawner.SetPosition(modelPosition + rear * (TrapperSettings::DRONE_SPAWNER_OFFSET * m_levelScale));
			spawner.SetRotation(CreateBarrelRotation(rear));
			const float width = TrapperSettings::DRONE_SPAWNER_WIDTH;
			spawner.SetScale(Vector3(width, width, TrapperSettings::DRONE_SPAWNER_LENGTH) * m_levelScale);
			spawner.Update();
		}
	}

	// Flank Guard
	else if (PlayerEvolution::UsesRearPropulsion(m_tankClass))
	{
		UpdateRearPropulsion(direction);
	}
	else if (m_tankClass == PlayerEvolution::FlankGuard)
	{
		UpdateFlankGuard(direction);
	}

	// Smasher
	else if (PlayerEvolution::IsSmasherFamily(m_tankClass))
	{
		m_stalkerBodyPosition = modelPosition;
		m_stalkerBodyRotation = bodyRotation;
		UpdateSmasher(modelPosition);
	}

	// Sprayer
	else if (m_tankClass == PlayerEvolution::Sprayer)
	{
		UpdateSprayer(direction);
	}

	// モデル更新
	m_bodyRender.Update();

	m_barrelRender1.Update();

	m_barrelRender2.Update();

	m_barrelRender3.Update();

	m_barrelRender4.Update();

	m_barrelRender5.Update();

	m_machineGunBarrelRender.Update();

	m_trapperBarrelRender.Update();

}

// Render
void TankVisual::Render(RenderContext& rc, float opacity)
{
	if (PlayerEvolution::CanCloak(m_tankClass) && opacity < 1.0f)
	{
		if (opacity > 0.0f)
			RenderStalkerFade(opacity);
		return;
	}
	// 本体
	if (m_tankClass == PlayerEvolution::Annihilator)
	{
		m_annihilatorBody.Draw(rc);
		m_annihilatorBarrel.Draw(rc);
		return;
	}
	if (m_tankClass == PlayerEvolution::Necromancer || m_tankClass == PlayerEvolution::Factory)
		m_necromancerBody.Draw(rc);
	else
		m_bodyRender.Draw(rc);
	if (const int count = PlayerEvolution::GetPeripheralTurretCount(m_tankClass))
	{
		auto barrels = GetBarrels();
		for (int i = 0; i < count; ++i)
		{
			barrels[i]->Draw(rc);
			m_peripheralTurretBases[i].Draw(rc);
		}
		return;
	}
	if (TwinEvolution::Find(m_tankClass) != nullptr)
	{
		RenderTwinEvolution(rc);
		return;
	}

	// Basic
	if (m_tankClass == PlayerEvolution::Basic)
	{
		RenderBasic(rc);

		return;
	}

	// Twin
	if (m_tankClass == PlayerEvolution::Twin)
	{
		RenderTwin(rc);

		return;
	}

	// Triple Shot
	if (m_tankClass == PlayerEvolution::TripleShot)
	{
		RenderTripleShot(rc);

		return;
	}

	// Quad Tank
	if (m_tankClass == PlayerEvolution::QuadTank)
	{
		RenderQuadTank(rc);

		return;
	}

	// Twin Flank
	if (m_tankClass == PlayerEvolution::TwinFlank)
	{
		RenderTwinFlank(rc);

		return;
	}

	// Sniper
	if (m_tankClass == PlayerEvolution::Sniper)
	{
		RenderSniper(rc);

		return;
	}

	if (m_tankClass == PlayerEvolution::Stalker)
	{
		m_machineGunBarrelRender.Draw(rc);
		return;
	}
	if (m_tankClass == PlayerEvolution::Ranger)
	{
		RenderRanger(rc);
		return;
	}

	// Assassin
	if (m_tankClass == PlayerEvolution::Assassin)
	{
		RenderAssassin(rc);

		return;
	}

	if (HunterEvolution::Find(m_tankClass))
	{
		RenderHunterEvolution(rc);
		return;
	}

	// Hunter
	if (m_tankClass == PlayerEvolution::Hunter || m_tankClass == PlayerEvolution::Skimmer)
	{
		RenderHunter(rc);

		return;
	}

	// Trapper
	if (m_tankClass == PlayerEvolution::Trapper || m_tankClass == PlayerEvolution::MegaTrapper ||
	         m_tankClass == PlayerEvolution::TriTrapper || m_tankClass == PlayerEvolution::AutoTrapper ||
	         m_tankClass == PlayerEvolution::Overtrapper || PlayerEvolution::UsesManualDrones(m_tankClass))
	{
		RenderTrapper(rc);
		if (m_tankClass == PlayerEvolution::AutoTrapper)
			RenderAutoTurret(rc);

		return;
	}

	if (m_tankClass == PlayerEvolution::GunnerTrapper)
	{
		m_barrelRender1.Draw(rc);
		m_barrelRender2.Draw(rc);
		RenderTrapper(rc);
		return;
	}

	if (m_tankClass == PlayerEvolution::Gunner || m_tankClass == PlayerEvolution::AutoGunner)
	{
		const auto barrels = GetCoaxialBarrels();
		for (int i = 0; i < GunnerSettings::BARREL_COUNT; ++i)
			barrels[i]->Draw(rc);
		if (m_tankClass == PlayerEvolution::AutoGunner)
			RenderAutoTurret(rc);
		return;
	}

	// Machine Gun
	if (m_tankClass == PlayerEvolution::MachineGun)
	{
		RenderMachineGun(rc);

		return;
	}

	if (m_tankClass == PlayerEvolution::Rocketeer)
	{
		m_rocketeerBarrel.Draw(rc);
		return;
	}

	if (m_tankClass == PlayerEvolution::Destroyer || m_tankClass == PlayerEvolution::Hybrid)
	{
		m_barrelRender1.Draw(rc);
		if (m_tankClass == PlayerEvolution::Hybrid)
			m_droneSpawners[0].Draw(rc);
		return;
	}

	// Flank Guard
	if (PlayerEvolution::UsesRearPropulsion(m_tankClass) || m_tankClass == PlayerEvolution::FlankGuard)
	{
		RenderFlankGuard(rc);
		if (PlayerEvolution::UsesRearPropulsion(m_tankClass))
			m_barrelRender3.Draw(rc);
		if (m_tankClass == PlayerEvolution::Booster || m_tankClass == PlayerEvolution::Fighter)
		{
			m_barrelRender4.Draw(rc);
			m_barrelRender5.Draw(rc);
		}

		return;
	}

	// Smasher
	if (PlayerEvolution::IsSmasherFamily(m_tankClass))
	{
		RenderSmasher(rc);
		if (m_tankClass == PlayerEvolution::AutoSmasher)
			RenderAutoTurret(rc);

		return;
	}

	// Sprayer
	if (m_tankClass == PlayerEvolution::Sprayer)
	{
		RenderSprayer(rc);

		return;
	}
}
