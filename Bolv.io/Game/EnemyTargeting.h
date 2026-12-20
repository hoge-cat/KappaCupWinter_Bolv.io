#pragma once
class Enemy;
class Player;

/// <summary>
/// 周囲の戦車・図形・迫る弾から攻撃対象を選び、退避先も管理する。
/// </summary>
class EnemyTargeting
{
public:
	enum TargetType
	{
		TargetNone,
		TargetPlayer,
		TargetEnemy,
		TargetShape,
		TargetPlayerBullet,
		TargetEnemyBullet
	};

	/// <summary>索敵と、低HP時の退避判断を更新する。</summary>
	void Update(Enemy& owner, Player* player, float deltaTime);

	/// <summary>射撃の照準位置を取得する。</summary>
	const Vector3& GetTargetPosition() const
	{
		return m_targetPosition;
	}

	/// <summary>照準とは独立した移動先を取得する。</summary>
	const Vector3& GetMovementPosition() const
	{
		return m_movementPosition;
	}

	/// <summary>攻撃対象が見つかっているか判定する。</summary>
	bool HasTarget() const
	{
		return m_targetType != TargetNone;
	}

	bool IsTargetTank() const
	{
		return m_targetType == TargetPlayer || m_targetType == TargetEnemy;
	}
	bool IsTargetShape() const { return m_targetType == TargetShape; }

	/// <summary>低HPのため退避中か判定する。</summary>
	bool IsRetreating() const
	{
		return m_retreating;
	}

	/// <summary>迎撃対象の弾を狙っているか判定する。</summary>
	bool IsTargetProjectile() const
	{
		return m_targetType == TargetPlayerBullet || m_targetType == TargetEnemyBullet;
	}

	/// <summary>迫る弾を避ける横移動を続けているか判定する。</summary>
	bool IsDodging() const
	{
		return m_dodgeTimer > 0.0f;
	}

private:
	/// <summary>現在の対象を生存一覧から探し直し、消滅したポインターを参照しない。</summary>
	bool RefreshTarget(Enemy& owner, Player* player);
	/// <summary>距離と危険度を比較して対象を選択する。</summary>
	void SelectTarget(Enemy& owner, Player* player);
	/// <summary>退避または周囲の巡回に使う移動先を更新する。</summary>
	void UpdateMovementTarget(const Enemy& owner, float deltaTime);
	/// <summary>指定した範囲の乱数を返す。</summary>
	float RandomRange(float minValue, float maxValue);
	TargetType m_targetType = TargetNone;
	// このポインターは同一性の比較専用。現在の生存一覧にあることを確認してから使用する。
	const IGameObject* m_targetObject = nullptr;
	Vector3 m_targetPosition = Vector3::Zero;
	// 交戦相手への方向を基準とし、迎撃するたびに横へ照準がずれ続けるのを防ぐ。
	Vector3 m_interceptForward = Vector3(0, 0, 1);
	Vector3 m_movementPosition = Vector3::Zero;
	Vector3 m_threatPosition = Vector3::Zero;
	Vector3 m_wanderPosition = Vector3::Zero;
	bool m_hasThreat = false;
	bool m_retreating = false;
	// 危険が消えてもすぐ図形狩りへ戻らず、短時間は戦闘を優先する。
	float m_combatTimer = 0.0f;
	float m_dodgeTimer = 0.0f;
	Vector3 m_dodgePosition = Vector3::Zero;
	float m_reselectTimer = 0.0f;
	float m_wanderTimer = 0.0f;
};
