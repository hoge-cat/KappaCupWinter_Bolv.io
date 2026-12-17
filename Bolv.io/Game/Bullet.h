#pragma once

#include <cfloat>

/// <summary>
/// プレイヤーの弾の移動・命中・貫通力を管理する。
/// </summary>
class ShapeBox;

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

	void ConfigureDrone(int slot, const Vector3& destination, bool overseer, bool square = false);
	void ConfigureFactoryDrone(int slot, float shotDamage, float shotHealth, float shotSpeed, float shotInterval);
	void ConfigureSkimmerShell(float damage, float health, float speed, float interval, bool reverse);
	void ConfigureRocket(float damage, float health, float speed, float interval);
	bool HasPayload() const { return m_payloadShotInterval > 0.0f; }
	bool IsRocket() const { return m_rocketLaunchSpeed > 0.0f; }
	float GetSkimmerAngle() const { return m_skimmerAngle; }
	bool IsFactoryDrone() const { return m_factoryDrone; }
	void SetFactoryAim(const Vector3& direction) { m_factoryAim = direction; }
	const Vector3& GetFactoryFacing() const { return m_factoryFacing; }
	void ConfigureBattleshipDrone(int spawner, const Vector3& destination);
	bool IsBattleshipDrone() const { return m_battleshipDrone; }
	static bool TryConvertSquare(const ShapeBox& shape);
	bool IsSquareDrone() const { return m_squareDrone; }
	bool IsDrone() const { return m_droneSlot >= 0; }
	bool IsOverseerDrone() const { return m_overseerDrone; }
	int GetDroneSlot() const { return m_droneSlot; }
	void SetDroneDestination(const Vector3& destination) { m_droneDestination = destination; }
	const Vector3& GetDirection() const { return m_direction; }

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
		return IsDrone() ? m_droneVelocity : m_direction * m_speed;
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
		return IsDrone() && !m_battleshipDrone ? FLT_MAX : m_remainingTime;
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
	static constexpr float LIFETIME = 3.0f;
	float m_remainingTime = LIFETIME;

	void UpdateFactoryShooting(float deltaTime);
	void UpdatePayloadShooting(float deltaTime);
	float m_payloadShotInterval = 0.0f;
	float m_payloadShotCooldown = 0.0f;
	float m_payloadShotDamage = 0.0f;
	float m_payloadShotHealth = 0.0f;
	float m_payloadShotSpeed = 0.0f;
	float m_skimmerAngle = 0.0f;
	float m_skimmerSpin = 0.0f;
	float m_rocketLaunchSpeed = 0.0f;
	bool m_factoryDrone = false;
	Vector3 m_factoryAim = Vector3::Zero;
	Vector3 m_factoryFacing = Vector3::AxisZ;
	float m_factoryShotDamage = 0.0f;
	float m_factoryShotHealth = 0.0f;
	float m_factoryShotSpeed = 0.0f;
	float m_factoryShotInterval = 0.0f;
	float m_factoryShotCooldown = 0.0f;
	bool m_battleshipDrone = false;
	bool m_squareDrone = false;
	bool m_overseerDrone = false;
	int m_droneSlot = -1;
	Vector3 m_droneDestination = Vector3::Zero;
	Vector3 m_droneVelocity = Vector3::Zero;
	float m_droneImpactCooldown = 0.0f;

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
