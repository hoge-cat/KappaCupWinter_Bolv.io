#pragma once

class Player;

/// <summary>
/// プレイヤーと敵・図形の接触を処理する。
/// </summary>
class PlayerContact
{
public:
	/// <summary>
	/// 毎フレームの処理を更新する。
	/// </summary>
	void Update(Player& player);

private:
	// 接触ダメージの連続発生を防ぐ。
	float m_damageTimer = 0.0f;

	// ノックバックが毎フレーム大量に
	// 加算されるのを防ぐ。
	float m_knockbackTimer = 0.0f;
};