#pragma once

// RangerはAssassinの射撃性能を引き継ぎ、視野と砲身の根元の形を変更する。
// 参照: https://diepio.fandom.com/wiki/Ranger
namespace RangerSettings
{
	// 根元は既存の台形砲身を逆向き・短めに配置する。寸法は3D向けの調整値。
	constexpr float BASE_WIDTH = 1.20f;
	constexpr float BASE_LENGTH = 0.55f;
	constexpr float BASE_FORWARD = 55.0f;

	/// <summary>Wikiの概算視野比率（Ranger153%、Assassin134%）を3Dカメラ距離へ適用する。</summary>
	inline float GetCameraDistanceMultiplier(float assassinMultiplier)
	{
		return assassinMultiplier * (1.53f / 1.34f);
	}
}
