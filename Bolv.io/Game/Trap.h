#pragma once

// Trapperが発射するTrap。
// 描画はTrap自身では行わず、
// TrapRendererがまとめてインスタンシング描画する。
/// <summary>
/// プレイヤーのトラップの移動・接触・寿命を管理する。
/// </summary>
class Trap : public IGameObject
{
public:
	// Trap.tkm の外半径。
	static constexpr float BASE_RADIUS = 12.0f;
	static constexpr float DEFAULT_LIFETIME = 24.0f;

	/// <summary>
	/// 初期化する。
	/// </summary>
	bool Start();

	/// <summary>
	/// 毎フレームの処理を更新する。
	/// </summary>
	void Update();

	/// <summary>
	/// 画面へ描画する。
	/// </summary>
	void Render(RenderContext& rc);

	// 初期化
	/// <summary>
	/// 初期状態を設定する。
	/// </summary>
	void Init(const Vector3& position, const Vector3& direction, float damage, float speed, int penetration,
	          int collisionDamage, float levelScale, float lifetimeMultiplier = 1.0f);

	// TrapRenderer用
	/// <summary>
	/// 座標を取得する。
	/// </summary>
	const Vector3& GetPosition() const
	{
		return m_position;
	}

	/// <summary>
	/// 回転を取得する。
	/// </summary>
	const Quaternion& GetRotation() const
	{
		return m_rotation;
	}

	/// <summary>
	/// レベルに応じた拡大率を取得する。
	/// </summary>
	float GetLevelScale() const
	{
		return m_levelScale;
	}

	/// <summary>
	/// HPが0になっているか判定する。
	/// </summary>
	bool IsDead() const
	{
		return m_remainingTime <= 0.0f || m_penetration <= 0;
	}

private:
	/// <summary>
	/// XZ平面で点が線分の近くにあるか判定する。
	/// </summary>
	bool IsPointNearSegmentXZ(const Vector3& start, const Vector3& end, const Vector3& point, float radius) const;

private:
	// Position / Direction
	Vector3 m_position = Vector3::Zero;

	Vector3 m_direction = Vector3(0.0f, 0.0f, 1.0f);

	Quaternion m_rotation = Quaternion::Identity;

	// Movement
	float m_speed = 0.0f;

	Vector3 m_pushVelocity = Vector3::Zero;

	// Life
	float m_remainingTime = 24.0f;

	float m_tankHitCooldown = 0.0f;

	// Performance
	float m_damage = 8.4f;

	float m_penetration = 300;

	int m_collisionDamage = 210;

	// Size
	float m_levelScale = 1.0f;

	float m_radius = 12.0f;
};
