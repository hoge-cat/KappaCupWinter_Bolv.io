#include "stdafx.h"
#include "TankVisual.h"
#include "TankWeapon.h"
#include "TankStatsFormula.h"
#include "Bullet.h"
#include "Player.h"
#include "ControllerInput.h"

void TankVisual::UpdateSkimmer()
{
	const float outerWidth = TankStatsFormula::SKIMMER_OUTER_WIDTH;
	const float innerWidth = TankStatsFormula::SKIMMER_INNER_WIDTH;
	m_barrelRender1.SetScale(Vector3(outerWidth, outerWidth, TankStatsFormula::SKIMMER_OUTER_LENGTH) * m_levelScale);
	m_barrelRender2.SetScale(Vector3(innerWidth, innerWidth, TankStatsFormula::SKIMMER_INNER_LENGTH) * m_levelScale);
}

void TankWeapon::ConfigureSkimmerPayload(const Player& player, Bullet& bullet)
{
	const auto& stats = player.GetStats();
	const float interval = stats.GetReloadInterval() / TankStatsFormula::GetReloadInterval(0) / 3.0f;
	const bool reverse = ControllerInput::IsCurrent()
	    ? ControllerInput::Held(XINPUT_GAMEPAD_RIGHT_SHOULDER)
	    : (GetAsyncKeyState(VK_MBUTTON) & 0x8000) != 0;
	bullet.ConfigureSkimmerShell(stats.GetBulletDamageValue() * 0.18f, stats.GetBulletPenetrationValue(),
	                             stats.GetBulletSpeedValue() * 0.90f, interval, reverse);
}

void TankWeapon::FireSkimmer(const Vector3& playerPosition, const Vector3& aimDirection)
{
		Fire(playerPosition, aimDirection, 0.0f, 0.0f, TankStatsFormula::SKIMMER_BULLET_SCALE,
		     TankStatsFormula::SKIMMER_INNER_LENGTH);
}

TankWeapon::ProjectileModifiers TankWeapon::GetSkimmerProjectileModifiers()
{
	return {1.5f, 2.0f, 0.7f};
}
