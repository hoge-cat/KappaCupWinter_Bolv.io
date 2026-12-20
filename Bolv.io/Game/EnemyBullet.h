#pragma once

class Enemy;
class ShapeBox;

/// <summary>
/// 敵の弾の移動・命中・貫通力を管理する。
/// </summary>
class EnemyBullet : public IGameObject
{
public:
	/// <summary>
	/// 初期化する。
	/// </summary>
	bool Start();
	enum class Kind { Shot, Trap, Drone, SquareDrone, FactoryDrone, BattleshipDrone, SkimmerShell, Rocket };
	void ConfigureSpecial(Kind kind, float radius, float lifetime, float payloadInterval = 0.0f,
	                      bool reverseSpin = false);
	void GuideDrone(const Vector3& destination, bool attack);
	Kind GetKind() const { return m_kind; }
	float GetPayloadAngle() const { return m_payloadAngle; }
	bool IsDrone() const;
	const Vector3& GetDirection() const { return m_direction; }
	const Vector3& GetFactoryFacing() const { return m_attack ? m_factoryAim : m_direction; }
	void SetFactoryAim(const Vector3& aim) { m_factoryAim = aim; }
	void SetFlightDirection(const Vector3& direction) { m_direction = direction; }

	// ボス弾も既存の相殺・被弾処理を使い、寿命・移動・図形との接触を切り替える。
	/// <summary>
	/// ボス弾の移動・寿命・図形との接触を設定する。
	/// </summary>
	/// <param name="trap">トラップとして移動・描画する場合はtrue。</param>
	/// <param name="direction">高さを含む発射方向。</param>
	/// <param name="ignoreShapes">図形を傷つけず通り抜ける場合はtrue。</param>
	void ConfigureBossProjectile(bool trap, const Vector3& direction, bool ignoreShapes = false)
	{
		m_bossProjectile = true;
		m_bossTrap = trap;
		m_ignoreShapes = ignoreShapes;
		m_remainingTime = trap ? 8.0f : 4.0f;
		// 通常敵弾の水平移動は変えず、ボス砲塔だけ高さを含む狙い撃ちに対応する。
		m_direction = direction;
		if (m_direction.LengthSq() > 0.000001f)
		{
			m_direction.Normalize();
		}
		if (trap)
		{
			m_radius = 14.0f * m_levelScale;
		}
	}

	/// <summary>
	/// 弾を消滅する状態にする。
	/// </summary>
	void DestroyProjectile()
	{
		m_bulletHealth = 0;
	}

	/// <summary>
	/// ボスが発射した弾か判定する。
	/// </summary>
	bool IsBossProjectile() const
	{
		return m_bossProjectile;
	}

	/// <summary>
	/// ボスが発射したトラップか判定する。
	/// </summary>
	bool IsBossTrap() const
	{
		return m_bossTrap;
	}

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
	/// <param name="collisionDamage">相殺時に相手の弾へ与えるダメージ。</param>
	/// <param name="levelScale">弾の拡大率。</param>
	/// <param name="owner">発射した敵。Defenderの弾ではnullptr。</param>
	void Init(const Vector3& position, const Vector3& direction, float damage, float speed, float penetration,
	          float collisionDamage, float levelScale, Enemy* owner);

	/// <summary>
	/// 自分の弾を攻撃対象から除外するため、発射した敵を取得する。
	/// </summary>
	const Enemy* GetOwner() const
	{
		return m_owner;
	}

	/// <summary>
	/// 迎撃の予測に使う現在の速度を取得する。
	/// </summary>
	Vector3 GetVelocity() const
	{
		return m_kind == Kind::FactoryDrone ? m_factoryVelocity : m_direction * m_speed;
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

	// 状態
	/// <summary>
	/// HPが0になっているか判定する。
	/// </summary>
	bool IsDead() const
	{
		return m_bulletHealth <= 0;
	}

	/// <summary>
	/// 弾同士の衝突威力を取得する。
	/// </summary>
	float GetCollisionDamage() const
	{
		return m_collisionDamage;
	}

	/// <summary>
	/// 弾の衝突によって貫通力を減らす。
	/// </summary>
	void TakeCollisionDamage(float damage)
	{
		if (damage <= 0)
		{
			return;
		}

		m_bulletHealth -= damage;
	}

	// Player Bulletとの衝突
	/// <summary>
	/// プレイヤーの弾との命中を判定する。
	/// </summary>
	bool IsHitByBullet(const Vector3& start, const Vector3& end, float bulletRadius) const;

private:
	/// <summary>発射した敵の生存を確認し、撃破スコアを加算する。</summary>
	void GiveOwnerScore(int amount);

	// Playerとの衝突判定
	/// <summary>
	/// 弾がプレイヤーに命中したか判定する。
	/// </summary>
	bool IsHitPlayer(const Vector3& start, const Vector3& end, const Vector3& playerPosition, float playerRadius) const;

private:
	void UpdateSpecial(float deltaTime);
	bool TryConvertShape(ShapeBox& shape, float damage);
	Kind m_kind = Kind::Shot;
	Vector3 m_factoryAim = Vector3::AxisZ;
	Vector3 m_factoryVelocity = Vector3::Zero;
	Vector3 m_destination = Vector3::Zero;
	bool m_attack = false;
	float m_launchSpeed = 0.0f;
	float m_payloadInterval = 0.0f;
	float m_payloadCooldown = 0.0f;
	float m_payloadAngle = 0.0f;
	float m_payloadSpin = 240.0f;
	float m_payloadDamage = 0.0f;
	float m_payloadHealth = 0.0f;
	float m_shapeContactCooldown = 0.0f;
	bool m_bossProjectile = false;
	bool m_bossTrap = false;
	bool m_ignoreShapes = false;
	Vector3 m_position = Vector3::Zero;

	Vector3 m_direction = Vector3::Zero;

	// 発射者
	// 自分自身の弾が
	// 自分に当たるのを防ぐ。
	Enemy* m_owner = nullptr;

	// Bullet性能
	float m_speed = 300.0f;

	float m_remainingTime = 3.0f;

	// Tank・Shapeへ与えるDamage。
	float m_damage = 1;

	// Bullet Penetration
	// 弾そのもののHPとして扱う。
	float m_bulletHealth = 100;

	// 弾同士で衝突した時のDamage。
	float m_collisionDamage = 100;

	// サイズ
	float m_levelScale = 1.0f;

	float m_radius = 6.0f;
};
