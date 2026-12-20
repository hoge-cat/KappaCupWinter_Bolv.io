#include "stdafx.h"
#include "EnemyRenderer.h"
#include "Enemy.h"
#include "GunnerSettings.h"
#include "TankStatsFormula.h"
#include "TrapperSettings.h"
#include <cmath>

namespace
{
	using Class = PlayerEvolution;
	Quaternion Facing(const Vector3& direction)
	{
		Quaternion rotation = Quaternion::Identity;
		rotation.SetRotationDeg(Vector3::AxisY, std::atan2(direction.x, direction.z) * 57.29578f + 180.0f);
		return rotation;
	}
}

void EnemyRenderer::InitSpecialModels()
{
	const char* models[] = {"Assets/modelData/tank/TankTrapperBarrel.tkm",
	                        "Assets/modelData/tank/BattleshipSpawner.tkm",
	                        "Assets/modelData/tank/TankBarrel.tkm"};
	for (int batch = 0; batch < 3; ++batch)
	{
		const auto up = batch == 1 ? enModelUpAxisY : enModelUpAxisZ;
		if (batch == 1)
			m_specialBarrels[batch].Init(models[batch], nullptr, 0, up, true, SPECIAL_CAPACITY, false,
			                            "Assets/shader/preProcess/NecromancerSideSurface.fx");
		else
			m_specialBarrels[batch].Init(models[batch], nullptr, 0, up, true, SPECIAL_CAPACITY, false);
		for (int i = 0; i < SPECIAL_CAPACITY; ++i)
			m_specialBarrels[batch].RemoveInstance(i);
	}
	m_squareBodies.Init("Assets/modelData/shape/ShapeBox.tkm", nullptr, 0, enModelUpAxisY, true, MAX_INSTANCE, false,
	                    "Assets/shader/preProcess/EnemyDroneSurface.fx");
	m_landmineShell.Init("Assets/modelData/tank/TankSmasherShell.tkm", nullptr, 0, enModelUpAxisZ, true, MAX_INSTANCE, false);
	for (int i = 0; i < MAX_INSTANCE; ++i)
		ClearSpecialBody(i);
}

void EnemyRenderer::ClearSpecialBody(int slot)
{
	m_squareBodies.RemoveInstance(slot);
	m_landmineShell.RemoveInstance(slot);
}

void EnemyRenderer::AppendSpecialModels(const Enemy& enemy, int slot, const Vector3& center, const Vector3& forward, float scale)
{
	const auto tank = enemy.GetTankClass();
	const auto append = [&](int batch, const Vector3& position, const Vector3& direction, float width, float length)
	{
		int& count = m_specialCounts[batch];
		if (count < SPECIAL_CAPACITY)
			m_specialBarrels[batch].UpdateInstancingData(count++, position, Facing(direction), Vector3(width, width, length) * scale);
	};

	if (tank == Class::Landmine)
	{
		Quaternion rotation = Quaternion::Identity;
		rotation.SetRotationDeg(Vector3::AxisY, m_landmineRotationDeg);
		m_landmineShell.UpdateInstancingData(slot, center, rotation, Vector3::One * scale);
	}
	if (tank == Class::Necromancer || tank == Class::Factory)
		m_squareBodies.UpdateInstancingData(slot, center + forward * (21.0f * scale), Facing(forward), Vector3::One * scale);

	switch (tank)
	{
	case Class::Trapper: case Class::MegaTrapper: case Class::TriTrapper: case Class::Overtrapper:
	case Class::AutoTrapper: case Class::GunnerTrapper:
	{
		const bool mega = tank == Class::MegaTrapper;
		const bool rear = tank == Class::GunnerTrapper;
		const int count = tank == Class::TriTrapper ? 3 : 1;
		const float width = mega ? TrapperSettings::MEGA_LAUNCHER_WIDTH
		    : rear ? GunnerSettings::REAR_LAUNCHER_WIDTH : TrapperSettings::LAUNCHER_WIDTH;
		const float length = mega ? TrapperSettings::MEGA_LAUNCHER_LENGTH
		    : rear ? GunnerSettings::REAR_LAUNCHER_LENGTH : TrapperSettings::LAUNCHER_LENGTH;
		for (int i = 0; i < count; ++i)
		{
			const Vector3 direction = rear ? forward * -1.0f : TrapperSettings::GetTriDirection(forward, i);
			append(0, center + direction * (TrapperSettings::LAUNCHER_OFFSET * scale), direction, width, length);
		}
		break;
	}
	default: break;
	}

	switch (tank)
	{
	case Class::Overseer: case Class::Overlord: case Class::Manager: case Class::Overtrapper:
	case Class::Hybrid: case Class::Battleship: case Class::Factory: case Class::Necromancer:
	{
		const int count = tank == Class::Overlord || tank == Class::Battleship ? 4 :
		    tank == Class::Overseer || tank == Class::Overtrapper || tank == Class::Necromancer ? 2 : 1;
		for (int i = 0; i < count; ++i)
		{
			Vector3 direction = forward;
			Vector3 base = center;
			if (tank == Class::Battleship)
			{
				direction = TrapperSettings::GetBattleshipSpawnerDirection(forward, i);
				base = TrapperSettings::GetBattleshipSpawnerPosition(center, forward, i, scale);
			}
			else if (tank == Class::Hybrid)
				direction = forward * -1.0f;
			else if (tank == Class::Overtrapper)
				direction = TrapperSettings::GetTriDirection(forward, i + 1);
			else if (count > 1)
				direction = TrapperSettings::GetManualSpawnerDirection(forward, i, tank == Class::Overlord);
			append(1, base + direction * (32.0f * scale), direction * -1.0f, 1.05f, 0.78f);
		}
		break;
	}
	default: break;
	}

	const int peripheral = Class::GetPeripheralTurretCount(tank);
	const bool central = tank == Class::AutoGunner || tank == Class::AutoTrapper || tank == Class::AutoSmasher;
	const auto& aims = enemy.GetTurretDirections();
	for (int i = 0; i < (central ? 1 : peripheral); ++i)
	{
		const Vector3 outward = central ? forward : TrapperSettings::GetPeripheralTurretDirection(forward, i, peripheral);
		const Vector3 pivot = center + Vector3::AxisY * ((central ? TrapperSettings::AUTO_TURRET_HEIGHT : TrapperSettings::AUTO3_TURRET_HEIGHT) * scale) +
		    (central ? Vector3::Zero : outward * (TrapperSettings::AUTO3_TURRET_OFFSET * scale));
		append(2, pivot, aims[i].LengthSq() > 0.0f ? aims[i] : outward, 0.55f, 0.62f);
	}
	if (tank == Class::Fighter)
	{
		const Vector3 right(forward.z, 0.0f, -forward.x);
		append(2, center, right, TankStatsFormula::FIGHTER_SIDE_WIDTH, TankStatsFormula::FIGHTER_SIDE_LENGTH);
		append(2, center, right * -1.0f, TankStatsFormula::FIGHTER_SIDE_WIDTH, TankStatsFormula::FIGHTER_SIDE_LENGTH);
	}
}

void EnemyRenderer::DrawSpecialModels(RenderContext& rc)
{
	for (int batch = 0; batch < 3; ++batch)
	{
		for (int i = m_specialCounts[batch]; i < m_previousSpecialCounts[batch]; ++i)
			m_specialBarrels[batch].RemoveInstance(i);
		m_previousSpecialCounts[batch] = m_specialCounts[batch];
		if (m_specialCounts[batch] > 0)
			m_specialBarrels[batch].Draw(rc);
	}
	m_squareBodies.Draw(rc);
	m_landmineShell.Draw(rc);
}
