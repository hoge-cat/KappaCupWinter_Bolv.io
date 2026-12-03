#pragma once

class Enemy;
class Player;

// Enemyが現在誰を狙うか管理する。
/// <summary>
/// 敵戦車の攻撃対象を選ぶ。
/// </summary>
class EnemyTargeting
{
public:
	enum TargetType
	{
		TargetPlayer,
		TargetEnemy
	};

	/// <summary>
	/// 毎フレームの処理を更新する。
	/// </summary>
	void Update(Enemy& owner, Player* player, float deltaTime);

	/// <summary>
	/// 狙っている座標を取得する。
	/// </summary>
	const Vector3& GetTargetPosition() const
	{
		return m_targetPosition;
	}

	/// <summary>
	/// プレイヤーを狙っているか判定する。
	/// </summary>
	bool IsTargetPlayer() const
	{
		return m_targetType == TargetPlayer;
	}

	/// <summary>
	/// 狙っている敵を取得する。
	/// </summary>
	Enemy* GetTargetEnemy() const
	{
		return m_targetEnemy;
	}

private:
	// ターゲット選択
	/// <summary>
	/// 攻撃対象を選ぶ。
	/// </summary>
	void SelectTarget(Enemy& owner, Player* player);

	// 現在のターゲットがまだ存在するか確認
	/// <summary>
	/// 現在の攻撃対象を更新する。
	/// </summary>
	bool RefreshTarget(Enemy& owner, Player* player);

	/// <summary>
	/// 指定した範囲の乱数を返す。
	/// </summary>
	float RandomRange(float minValue, float maxValue);

private:
	TargetType m_targetType = TargetPlayer;

	// Enemyターゲット
	Enemy* m_targetEnemy = nullptr;

	// 現在狙っている位置
	Vector3 m_targetPosition = Vector3::Zero;

	// ターゲット再選択までの時間
	float m_reselectTimer = 0.0f;
};