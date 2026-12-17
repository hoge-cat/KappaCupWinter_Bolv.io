#include "stdafx.h"
#include "TankVisual.h"
#include "TrapperSettings.h"

// UpdateTrapper
void TankVisual::UpdateTrapper(const Vector3& modelPosition, const Vector3& direction)
{
	const bool factory = m_tankClass == PlayerEvolution::Factory;
	if (factory || m_tankClass == PlayerEvolution::Necromancer)
	{
		UpdateSquareTankSpawners(modelPosition, direction, factory);
		return;
	}

	if (m_tankClass == PlayerEvolution::Battleship)
	{
		UpdateBattleshipSpawners(modelPosition, direction);
		return;
	}

	const bool mega = m_tankClass == PlayerEvolution::MegaTrapper;
	const float offset = mega ? TrapperSettings::MEGA_LAUNCHER_OFFSET : TrapperSettings::LAUNCHER_OFFSET;
	const float width = mega ? TrapperSettings::MEGA_LAUNCHER_WIDTH : TrapperSettings::LAUNCHER_WIDTH;
	const float length = mega ? TrapperSettings::MEGA_LAUNCHER_LENGTH : TrapperSettings::LAUNCHER_LENGTH;

	// 砲身の位置
	const Vector3 barrelPosition = modelPosition + direction * (offset * m_levelScale);

	m_trapperBarrelRender.SetPosition(barrelPosition);

	// 砲身の大きさ
	const Vector3 trapperBarrelScale = Vector3(width, width, length) * m_levelScale;

	m_trapperBarrelRender.SetScale(trapperBarrelScale);

	const bool overtrapper = m_tankClass == PlayerEvolution::Overtrapper;
	const bool overseer = PlayerEvolution::UsesManualDrones(m_tankClass);
	const bool manager = m_tankClass == PlayerEvolution::Manager;
	const bool overlord = m_tankClass == PlayerEvolution::Overlord;
	const bool usesDroneSpawners = overtrapper || overseer;
	if (usesDroneSpawners || m_tankClass == PlayerEvolution::TriTrapper)
	{
		const float sideOffset = usesDroneSpawners ? TrapperSettings::DRONE_SPAWNER_OFFSET : offset;
		const Vector3 sideScale = usesDroneSpawners
		    ? Vector3(TrapperSettings::DRONE_SPAWNER_WIDTH, TrapperSettings::DRONE_SPAWNER_WIDTH,
		              TrapperSettings::DRONE_SPAWNER_LENGTH) * m_levelScale
		    : trapperBarrelScale;
		for (int i = 0; i < (manager ? 1 : overlord ? 4 : 2); ++i)
		{
			const Vector3 facing = manager ? direction : overseer ? TrapperSettings::GetManualSpawnerDirection(direction, i, overlord)
			                               : TrapperSettings::GetTriDirection(direction, i + 1);
			const auto updateSideBarrel = [&](auto& barrel)
			{
				barrel.SetPosition(modelPosition + facing * (sideOffset * m_levelScale));
				barrel.SetRotation(CreateBarrelRotation(facing));
				barrel.SetScale(sideScale);
				barrel.Update();
			};
			if (manager)
			{
				m_managerSpawnerPosition = modelPosition + facing * (sideOffset * m_levelScale);
				m_managerSpawnerScale = sideScale;
				m_stalkerBarrelRotation = CreateBarrelRotation(facing);
			}
			if (usesDroneSpawners)
				updateSideBarrel(m_droneSpawners[i]);
			else
				updateSideBarrel(m_triTrapperSideBarrels[i]);
		}
	}
}

// RenderTrapper
void TankVisual::RenderTrapper(RenderContext& rc)
{
	if (m_tankClass == PlayerEvolution::Factory)
	{
		m_necromancerSides[0].Draw(rc);
		return;
	}
	if (m_tankClass == PlayerEvolution::Battleship)
	{
		for (auto& spawner : m_battleshipSpawners)
			spawner.Draw(rc);
		return;
	}
	if (m_tankClass == PlayerEvolution::Necromancer)
	{
		for (auto& side : m_necromancerSides)
			side.Draw(rc);
		return;
	}
	if (!PlayerEvolution::UsesManualDrones(m_tankClass))
		m_trapperBarrelRender.Draw(rc);
	if (m_tankClass == PlayerEvolution::Overtrapper || PlayerEvolution::UsesManualDrones(m_tankClass))
	{
		const int count = m_tankClass == PlayerEvolution::Manager ? 1 :
		                  m_tankClass == PlayerEvolution::Overlord ? 4 : 2;
		for (int i = 0; i < count; ++i)
			m_droneSpawners[i].Draw(rc);
	}
	else if (m_tankClass == PlayerEvolution::TriTrapper)
	{
		for (auto& barrel : m_triTrapperSideBarrels)
			barrel.Draw(rc);
	}
}
