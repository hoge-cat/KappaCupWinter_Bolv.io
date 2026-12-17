#include "stdafx.h"
#include "TankVisual.h"
#include "TrapperSettings.h"

void TankVisual::UpdateBattleshipSpawners(const Vector3& modelPosition, const Vector3& direction)
{
		const Vector3 spawnerScale(TrapperSettings::BATTLESHIP_SPAWNER_WIDTH, TrapperSettings::BATTLESHIP_SPAWNER_HEIGHT,
		                           TrapperSettings::BATTLESHIP_SPAWNER_LENGTH);
		for (int i = 0; i < 4; ++i)
		{
			auto& spawner = m_battleshipSpawners[i];
			spawner.SetPosition(TrapperSettings::GetBattleshipSpawnerPosition(modelPosition, direction, i, m_levelScale));
			spawner.SetRotation(CreateBarrelRotation(TrapperSettings::GetBattleshipSpawnerDirection(direction, i) * -1.0f));
			spawner.SetScale(spawnerScale * m_levelScale);
			spawner.Update();
		}
}
