#pragma once
#include "PlayerEvolution.h"

// Twin系の最終進化は、射撃・モデル・カードで共通の砲身配置を使う。
namespace TwinEvolution
{
	struct Barrel
	{
		float angle;
		float sideOffset;
		float length;
		float width;
		float bulletSize;
	};

	struct Pattern
	{
		const Barrel* barrels;
		int count;
		float damage;
		float penetration;
		float recoil;
	};

	const Pattern& GetTripletPattern();
	const Pattern& GetPentaShotPattern();
	const Pattern& GetSpreadShotPattern();
	const Pattern& GetOctoTankPattern();
	const Pattern& GetTripleTwinPattern();

	/// <summary>Twin系の最終進化の砲身配置と、Basic基準の弾性能を取得する。</summary>
	inline const Pattern* Find(PlayerEvolution::TankClass tankClass)
	{
		switch (tankClass)
		{
		case PlayerEvolution::TripleTwin:
			return &GetTripleTwinPattern();
		case PlayerEvolution::OctoTank:
			return &GetOctoTankPattern();
		case PlayerEvolution::Triplet:
			return &GetTripletPattern();
		case PlayerEvolution::PentaShot:
			return &GetPentaShotPattern();
		case PlayerEvolution::SpreadShot:
			return &GetSpreadShotPattern();
		default:
			return nullptr;
		}
	}

	/// <summary>射撃グループの発射間隔を取得する。各砲身の1周期をTripletは3、Octoは2で等分する。</summary>
	inline float GetReloadInterval(PlayerEvolution::TankClass tankClass, int level)
	{
		if (level < 0)
			level = 0;
		if (level > 7)
			level = 7;
		if (tankClass == PlayerEvolution::SpreadShot)
		{
			const int ticks[] = {30, 28, 26, 23, 21, 20, 18, 16};
			return ticks[level] * 0.04f;
		}
		const float interval = (15 - level) * 0.04f;
		if (tankClass == PlayerEvolution::OctoTank || tankClass == PlayerEvolution::TripleTwin)
			return interval * 0.5f;
		return tankClass == PlayerEvolution::Triplet ? interval / 3.0f : interval;
	}
}
