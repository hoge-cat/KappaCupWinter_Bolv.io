#pragma once
#include "TwinEvolution.h"

namespace EnemyLoadout
{
	// 追加した敵機体は同じ砲身定義をモデルと射撃の双方で使う。
	const TwinEvolution::Pattern* Find(PlayerEvolution::TankClass tankClass);
	bool HasPrimaryGun(PlayerEvolution::TankClass tankClass);
	float Reload(PlayerEvolution::TankClass tankClass, int nextStep, int level, float basicInterval);
	float BulletSpeedMultiplier(PlayerEvolution::TankClass tankClass);
}
