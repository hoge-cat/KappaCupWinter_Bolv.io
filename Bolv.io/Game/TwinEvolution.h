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

	/// <summary>Twin系の最終進化の砲身配置と、Basic基準の弾性能を取得する。</summary>
	inline const Pattern* Find(PlayerEvolution::TankClass tankClass)
	{
		// 参照: diepio.fandom.com/wiki/Triplet、Penta_Shot、Spread_Shot
		// 2026-12-07確認: Wiki掲載値を基準とする。
		// Penta/Spreadの2025-11-22弱体化は履歴に記載があるが、正確な倍率は未確認。
		// 砲身の角度・寸法・反動は3D向けの調整値で、本家内部値ではない。
		// Wikiの威力: Triplet 4.2+1.8n、Penta 3.5+1.5n。
		// モデル寸法は本家のシルエットを3D向けに調整した値。
		static const Barrel triplet[] = {
		    {0, 0, 1.20f, 0.75f, 1.0f}, {0, -16, 1.05f, 0.75f, 1.0f}, {0, 16, 1.05f, 0.75f, 1.0f}};
		static const Barrel penta[] = {{0, 0, 1.20f, 1.0f, 1.0f},
		                               {-17.5f, 0, 1.10f, 1.0f, 1.0f},
		                               {17.5f, 0, 1.10f, 1.0f, 1.0f},
		                               {-35, 0, 1.0f, 1.0f, 1.0f},
		                               {35, 0, 1.0f, 1.0f, 1.0f}};
		static const Barrel spread[] = {
		    {0, 0, 1.20f, 1.0f, 1.0f},     {-15, 0, 1.10f, 0.60f, 0.60f}, {15, 0, 1.10f, 0.60f, 0.60f},
		    {-30, 0, 1.05f, 0.60f, 0.60f}, {30, 0, 1.05f, 0.60f, 0.60f},  {-45, 0, 1.0f, 0.60f, 0.60f},
		    {45, 0, 1.0f, 0.60f, 0.60f},   {-60, 0, 0.95f, 0.60f, 0.60f}, {60, 0, 0.95f, 0.60f, 0.60f},
		    {-75, 0, 0.90f, 0.60f, 0.60f}, {75, 0, 0.90f, 0.60f, 0.60f}};
		// Octo Tankは45度間隔の8砲身。十字4本と斜め4本を半周期ずらして撃つ。
		// 参照: https://diepio.fandom.com/wiki/Octo_Tank （威力4.55+1.95n、Basicの0.65倍）
		static const Barrel octo[] = {{0, 0, 1.0f, 1.0f, 1.0f},   {45, 0, 1.0f, 1.0f, 1.0f},
		                              {90, 0, 1.0f, 1.0f, 1.0f},  {135, 0, 1.0f, 1.0f, 1.0f},
		                              {180, 0, 1.0f, 1.0f, 1.0f}, {225, 0, 1.0f, 1.0f, 1.0f},
		                              {270, 0, 1.0f, 1.0f, 1.0f}, {315, 0, 1.0f, 1.0f, 1.0f}};
		// Triple Twinは120度間隔のTwinを3組配置し、各組の左右を交互に撃つ。
		// https://diepio.fandom.com/wiki/Triple_Twin: 能力値はTwin Flankと共通。
		// Wiki掲載値の威力4.2+1.8n、貫通1.8+1.35nを基準とする。
		// 更新履歴にある2025-12-24の威力強化の正確な倍率は未確認。
		static const Barrel tripleTwin[] = {{0, -11, 1.0f, 1.0f, 1.0f},   {0, 11, 1.0f, 1.0f, 1.0f},
		                                    {120, -11, 1.0f, 1.0f, 1.0f}, {120, 11, 1.0f, 1.0f, 1.0f},
		                                    {240, -11, 1.0f, 1.0f, 1.0f}, {240, 11, 1.0f, 1.0f, 1.0f}};
		static const Pattern tripleTwinPattern = {tripleTwin, 6, 0.60f, 0.90f, 0.0f};
		static const Pattern octoPattern = {octo, 8, 0.65f, 1.0f, 0.0f};
		// 反動は3Dの移動速度に合わせた値。Spreadは小弾の面積補正も適用する。
		static const Pattern tripletPattern = {triplet, 3, 0.60f, 0.70f, 0.30f};
		static const Pattern pentaPattern = {penta, 5, 0.50f, 1.0f, 0.80f};
		static const Pattern spreadPattern = {spread, 11, 1.0f, 1.0f, 0.08f};
		switch (tankClass)
		{
		case PlayerEvolution::TripleTwin:
			return &tripleTwinPattern;
		case PlayerEvolution::OctoTank:
			return &octoPattern;
		case PlayerEvolution::Triplet:
			return &tripletPattern;
		case PlayerEvolution::PentaShot:
			return &pentaPattern;
		case PlayerEvolution::SpreadShot:
			return &spreadPattern;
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
