#include "stdafx.h"
#include "PentagonControl.h"
#include "ArenaBounds.h"
#include "Enemy.h"
#include "Player.h"
#include <algorithm>

bool PentagonControl::Contains(const Vector3& position)
{
	constexpr float radius = ArenaBounds::PENTAGON_NEST_RADIUS;
	return position.x * position.x + position.z * position.z <= radius * radius;
}

void PentagonControl::Start()
{
	m_started = true;
	m_remainingTime = 90.0f;
}

void PentagonControl::Update(Player& player, float deltaTime)
{
	const float elapsed = (std::min)(m_remainingTime, deltaTime);
	m_remainingTime -= elapsed;
	m_status = Status::Outside;
	if (!Contains(player.GetPosition()))
		return;
	m_status = Status::Controlled;
	QueryGOs<Enemy>("enemy", [&](Enemy* enemy)
	{
		if (!enemy || enemy->IsDead() || !Contains(enemy->GetPosition()))
			return true;
		m_status = Status::Contested;
		return false;
	});
	if (m_status == Status::Controlled)
	{
		m_controlTime += elapsed;
		const int fullSeconds = static_cast<int>(m_controlTime);
		if (fullSeconds > 0)
		{
			player.AddExperience(fullSeconds * 100);
			m_controlTime -= static_cast<float>(fullSeconds);
		}
	}
}
