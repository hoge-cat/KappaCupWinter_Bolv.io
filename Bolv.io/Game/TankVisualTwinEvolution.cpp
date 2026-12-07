#include "stdafx.h"
#include "TankVisual.h"
#include "TwinEvolution.h"
#include <cmath>

void TankVisual::UpdateTwinEvolution(const Vector3& position, const Vector3& direction)
{
	const auto* pattern = TwinEvolution::Find(m_tankClass);
	if (pattern == nullptr)
		return;
	for (int i = 0; i < pattern->count; ++i)
	{
		const auto& settings = pattern->barrels[i];
		const float angle = settings.angle * 3.14159265f / 180.0f;
		const Vector3 forward(direction.x * std::cos(angle) + direction.z * std::sin(angle), 0,
		                      -direction.x * std::sin(angle) + direction.z * std::cos(angle));
		const Vector3 right(forward.z, 0, -forward.x);
		auto& barrel = m_twinEvolutionBarrels[i];
		barrel.SetPosition(position + right * (settings.sideOffset * m_levelScale));
		barrel.SetRotation(CreateBarrelRotation(forward));
		barrel.SetScale(
		    Vector3(settings.width * m_levelScale, settings.width * m_levelScale, settings.length * m_levelScale));
		barrel.Update();
	}
}

void TankVisual::RenderTwinEvolution(RenderContext& rc)
{
	const auto* pattern = TwinEvolution::Find(m_tankClass);
	if (pattern == nullptr)
		return;
	// 外側から描き、中央の長い砲身を最後に重ねる。
	for (int i = pattern->count - 1; i >= 0; --i)
		m_twinEvolutionBarrels[i].Draw(rc);
}
