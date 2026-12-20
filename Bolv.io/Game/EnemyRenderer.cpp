#include "stdafx.h"
#include "EnemyRenderer.h"
#include "Enemy.h"

void EnemyRenderer::Render(RenderContext& rc)
{
	size_t slot = 0;
	QueryGOs<Enemy>("enemy", [&](Enemy* enemy)
	{
		if (!enemy || enemy->IsDead() || enemy->IsCloaked())
			return true;
		if (slot == m_visuals.size())
		{
			auto visual = std::make_unique<TankVisual>();
			visual->Init(true);
			m_visuals.push_back(std::move(visual));
		}
		auto& visual = *m_visuals[slot++];
		const auto tank = enemy->GetTankClass();
		visual.SetTankClass(tank);
		visual.SetLevelScale(enemy->GetLevelScale());
		const auto& position = enemy->GetPosition();
		const auto& forward = enemy->GetDirection();
		const auto& aims = enemy->GetTurretDirections();
		visual.Update(position, forward);
		if (PlayerEvolution::GetPeripheralTurretCount(tank))
			visual.UpdatePeripheralTurrets(position, forward, &aims);
		else if (tank == PlayerEvolution::AutoTrapper || tank == PlayerEvolution::AutoGunner ||
		         tank == PlayerEvolution::AutoSmasher)
			visual.UpdateAutoTurret(position, aims[0].LengthSq() > 0.0f ? aims[0] : forward);
		visual.Render(rc, enemy->GetCloakOpacity());
		return true;
	});
}
