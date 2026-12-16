#pragma once
#include "PlayerEvolution.h"

namespace BolvUI
{
	const Vector4 CLEAR_RESULT_BACKGROUND(0.82f, 0.90f, 0.96f, 1.0f);
	/// <summary>
	/// 値を0から1の範囲に収める。
	/// </summary>
	inline float Clamp01(float value)
	{
		return value < 0 ? 0 : (value > 1 ? 1 : value);
	}

	/// <summary>
	/// 単色の矩形スプライトを設定する。
	/// </summary>
	inline void Rect(SpriteRender& sprite, float width, float height, float x, float y, const Vector4& color)
	{
		sprite.Init("Assets/sprite/White.dds", width, height);
		sprite.SetPosition(Vector3(x, y, 0));
		sprite.SetMulColor(color);
		sprite.Update();
	}

	/// <summary>
	/// 文字を指定した中心位置に配置する。
	/// </summary>
	inline void Center(FontRender& font, const wchar_t* text, float x, float y, float scale)
	{
		const Vector2 size = g_graphicsEngine->GetFontEngine().MeasureText(text);
		if (text != font.GetText())
		{
			font.SetText(text);
		}
		font.SetPosition(Vector3(x, y, 0));
		font.SetPivot(size.x * 0.5f, 1.0f - size.y * 0.5f);
		font.SetScale(scale);
		font.SetColor(Vector4(1, 1, 1, 1));
		font.SetShadowParam(true, 1.0f, Vector4(0.15f, 0.15f, 0.15f, 0.9f));
	}

	/// <summary>
	/// 能力に対応する表示色を返す。
	/// </summary>
	inline Vector4 StatColor(int index)
	{
		// 本家ui_replace_colorsの並びは移動速度から回復まで。強化欄用に逆順へ並べる。
		// 参考: https://diepio.fandom.com/wiki/Console
		const unsigned int colors[] = {0xFCAD76, 0xF943FF, 0x8543FF, 0x437FFF, 0xFFDE43, 0xFF4343, 0x82FF43, 0x43FFF9};
		const unsigned int color = colors[index % 8];
		return Vector4(((color >> 16) & 255) / 255.0f, ((color >> 8) & 255) / 255.0f, (color & 255) / 255.0f, 1.0f);
	}

	/// <summary>
	/// 表示用の戦車名を返す。
	/// </summary>
	inline const wchar_t* TankName(PlayerEvolution::TankClass tankClass)
	{
		switch (tankClass)
		{
		case PlayerEvolution::Twin:
			return L"ツイン";
		case PlayerEvolution::Sniper:
			return L"スナイパー";
		case PlayerEvolution::MachineGun:
			return L"マシンガン";
		case PlayerEvolution::Fighter:
			return L"ファイター";
		case PlayerEvolution::Booster:
			return L"ブースター";
		case PlayerEvolution::TriAngle:
			return L"トライアングル";
		case PlayerEvolution::FlankGuard:
			return L"フランクガード";
		case PlayerEvolution::TripleShot:
			return L"トリプルショット";
		case PlayerEvolution::QuadTank:
			return L"クアッドタンク";
		case PlayerEvolution::TwinFlank:
			return L"ツインフランク";
		case PlayerEvolution::GunnerTrapper:
			return L"ガンナートラッパー";
		case PlayerEvolution::Gunner:
			return L"ガンナー";
		case PlayerEvolution::Predator:
			return L"プレデター";
		case PlayerEvolution::Streamliner:
			return L"ストリームライナー";
		case PlayerEvolution::Stalker:
			return L"ストーカー";
		case PlayerEvolution::Ranger:
			return L"レンジャー";
		case PlayerEvolution::Assassin:
			return L"アサシン";
		case PlayerEvolution::Hunter:
			return L"ハンター";
		case PlayerEvolution::AutoGunner:
			return L"オートガンナー";
		case PlayerEvolution::Factory:
			return L"ファクトリー";
		case PlayerEvolution::Battleship:
			return L"バトルシップ";
		case PlayerEvolution::Necromancer:
			return L"ネクロマンサー";
		case PlayerEvolution::Manager:
			return L"マネージャー";
		case PlayerEvolution::Overlord:
			return L"オーバーロード";
		case PlayerEvolution::Overseer:
			return L"オーバーシーア";
		case PlayerEvolution::Overtrapper:
			return L"オーバートラッパー";
		case PlayerEvolution::AutoTrapper:
			return L"オートトラッパー";
		case PlayerEvolution::TriTrapper:
			return L"トライトラッパー";
		case PlayerEvolution::MegaTrapper:
			return L"メガトラッパー";
		case PlayerEvolution::Trapper:
			return L"トラッパー";
		case PlayerEvolution::AutoSmasher:
			return L"オートスマッシャー";
		case PlayerEvolution::Landmine:
			return L"ランドマイン";
		case PlayerEvolution::Spike:
			return L"スパイク";
		case PlayerEvolution::Smasher:
			return L"スマッシャー";
		case PlayerEvolution::Destroyer:
			return L"デストロイヤー";
		case PlayerEvolution::Auto5:
			return L"オート5";
		case PlayerEvolution::Auto3:
			return L"オート3";
		case PlayerEvolution::Rocketeer:
			return L"ロケッティア";
		case PlayerEvolution::Skimmer:
			return L"スキマー";
		case PlayerEvolution::Hybrid:
			return L"ハイブリッド";
		case PlayerEvolution::Annihilator:
			return L"アナイアレイター";
		case PlayerEvolution::TripleTwin:
			return L"トリプルツイン";
		case PlayerEvolution::OctoTank:
			return L"オクトタンク";
		case PlayerEvolution::Triplet:
			return L"トリプレット";
		case PlayerEvolution::PentaShot:
			return L"ペンタショット";
		case PlayerEvolution::SpreadShot:
			return L"スプレッドショット";
		case PlayerEvolution::Sprayer:
			return L"スプレイヤー";
		default:
			return L"基本戦車";
		}
	}
} // namespace BolvUI
