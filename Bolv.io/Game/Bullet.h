#pragma once

/// <summary>
/// プレイヤーの弾の移動・命中・貫通力を管理する。
/// </summary>
class Bullet : public IGameObject
{
public:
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
	/// <param name="position">弾の生成座標。</param>
	/// <param name="direction">弾の進行方向。</param>
	/// <param name="damage">戦車・図形へ与えるダメージ。</param>
	/// <param name="speed">1秒あたりの移動速度。</param>
	/// <param name="penetration">弾の耐久力。ゲーム内部では100倍の単位で扱う。</param>
	/// <param name="collisionDamage">敵弾へ与える衝突ダメージ。貫通力と同じ単位。</param>
	/// <param name="levelScale">レベルと砲身による弾の拡大率。</param>
	void Init(const Vector3& position, const Vector3& direction, float damage, float speed, float penetration,
	          float collisionDamage, float levelScale);

	/// <summary>
	/// 索敵時に無効な弾を除外する。
	/// </summary>
	bool IsDead() const
	{
		return m_penetration <= 0 || m_remainingTime <= 0;
	}

	/// <summary>
	/// 迎撃の予測に使う現在の速度を取得する。
	/// </summary>
	Vector3 GetVelocity() const
	{
		return m_direction * m_speed;
	}

	/// <summary>
	/// 迎撃の衝突予測に使う、実際の弾の半径を取得する。
	/// </summary>
	float GetCollisionRadius() const
	{
		return m_radius;
	}

	/// <summary>
	/// 消滅前に到達できる距離の予測に使う、残り寿命を取得する。
	/// </summary>
	float GetRemainingLifetime() const
	{
		return m_remainingTime;
	}

	// Renderer用
	/// <summary>
	/// 座標を取得する。
	/// </summary>
	const Vector3& GetPosition() const
	{
		return m_position;
	}

	/// <summary>
	/// レベルに応じた拡大率を取得する。
	/// </summary>
	float GetLevelScale() const
	{
		return m_levelScale;
	}

private:
	// Position
	Vector3 m_position = Vector3::Zero;

	// Direction
	Vector3 m_direction = Vector3(0.0f, 0.0f, 1.0f);

	// Movement
	float m_speed = 500.0f;

	float m_remainingTime = 3.0f;

	// Level Scale
	float m_levelScale = 1.0f;

	float m_radius = 6.0f;

	// Bullet Damage
	float m_damage = 7;

	// Bullet Penetration
	// Bolv.io内部では100倍スケールを使用。
	// 倍率補正や弾同士の接触で生じる端数も保持する。
	// 0pt = 200
	// 1pt = 350
	// これはDiep.ioの
	// 2.0 / 3.5 / 5.0 ...
	// を100倍したもの。
	float m_penetration = 200;

	// Bullet vs Bullet
	float m_collisionDamage = 100;
};