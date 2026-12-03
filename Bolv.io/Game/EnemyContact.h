#pragma once

class Enemy;
class Player;

/// <summary>
/// 敵戦車とプレイヤー・敵・図形の接触を処理する。
/// </summary>
class EnemyContact
{
public:
	/// <summary>
	/// 毎フレームの処理を更新する。
	/// </summary>
	void Update(Enemy& enemy, const Vector3& enemyPosition, Player* player);

private:
	// Playerとの接触
	/// <summary>
	/// プレイヤーとの接触を処理する。
	/// </summary>
	void UpdatePlayerContact(Enemy& enemy, const Vector3& enemyCenter, Player* player);

	// Enemy同士の接触
	/// <summary>
	/// 敵戦車との接触を処理する。
	/// </summary>
	void UpdateEnemyContact(Enemy& enemy, const Vector3& enemyCenter);

	// Shapeとの接触
	/// <summary>
	/// 図形との接触を処理する。
	/// </summary>
	void UpdateShapeContact(Enemy& enemy, const Vector3& enemyCenter);

private:
	// Body Damage判定間隔
	float m_damageTimer = 0.0f;

	// ノックバック判定間隔
	float m_knockbackTimer = 0.0f;
};