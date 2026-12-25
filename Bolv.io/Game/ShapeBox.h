#pragma once
#include <cmath>
#include <cstdint>

/// <summary>
/// 図形の移動・当たり判定・耐久力を管理する。
/// </summary>
class ShapeBox : public IGameObject
{
public:
	enum class Type
	{
		Square,
		Triangle,
		Pentagon,
		Crasher,
		LargeCrasher,
		AlphaPentagon,
		Count
	};
	/// <summary>
	/// 図形の種類を設定する。
	/// </summary>
	void SetType(Type type);
	bool IsRare() const { return m_rare; }
	static bool IsCrasherType(Type type) { return type == Type::Crasher || type == Type::LargeCrasher; }
	bool IsCrasher() const { return IsCrasherType(m_type); }
	void SetNestSpawn(const Vector3& position)
	{
		m_hasZoneSpawn = true;
		m_spawnPosition = position;
		SetPosition(position);
	}

	/// <summary>
	/// 図形の種類を取得する。
	/// </summary>
	Type GetType() const
	{
		return m_type;
	}

	/// <summary>
	/// 破壊時の経験値を取得する。
	/// </summary>
	int GetExperienceReward() const;
	/// <summary>
	/// 当たり判定の半径を取得する。
	/// </summary>
	float GetCollisionRadius() const;
	/// <summary>
	/// 描画用の拡大率を取得する。
	/// </summary>
	float GetRenderScale() const;
	/// <summary>
	/// 高さを取得する。
	/// </summary>
	float GetHeight() const;
	/// <summary>
	/// 表示色を取得する。
	/// </summary>
	Vector4 GetColor() const;

	/// <summary>
	/// 初期化する。
	/// </summary>
	bool Start();

	/// <summary>
	/// 毎フレームの処理を更新する。
	/// </summary>
	void Update();

	// 見た目・当たり判定・押し戻しで同じ中心と回転を使う。
	/// <summary>
	/// 描画と当たり判定に共通の中心座標を取得する。
	/// </summary>
	Vector3 GetCenter() const
	{
		return m_position + Vector3(0, GetHeight() * 0.5f, 21);
	}

	/// <summary>
	/// 回転を取得する。
	/// </summary>
	Quaternion GetRotation() const;
	/// <summary>
	/// 描画用の座標を取得する。
	/// </summary>
	Vector3 GetRenderPosition() const;
	/// <summary>
	/// 図形を押す速度を加える。
	/// </summary>
	void AddImpulse(const Vector3& direction, float strength);

	/// <summary>
	/// 画面へ描画する。
	/// </summary>
	void Render(RenderContext& rc);

	/// <summary>
	/// 座標を設定する。
	/// </summary>
	void SetPosition(const Vector3& position)
	{
		m_position = position;
	}

	/// <summary>
	/// 座標を取得する。
	/// </summary>
	const Vector3& GetPosition() const
	{
		return m_position;
	}

	/// <summary>
	/// 現在HPの表示値を取得する。
	/// </summary>
	int GetHP() const
	{
		return static_cast<int>(std::ceil(m_hp));
	}

	/// <summary>
	/// 最大HPを取得する。
	/// </summary>
	int GetMaxHP() const;

	/// <summary>
	/// HPが最大値より減っているか判定する。
	/// </summary>
	bool IsDamaged() const
	{
		return m_hp > 0 && m_hp < GetMaxHP();
	}

	/// <summary>
	/// 有効なHPが残っているか判定する。
	/// </summary>
	bool IsAlive() const
	{
		return m_hp > 0;
	}

	// Square Body Damage
	// Diep.io Square:
	// HP = 10
	// Body Damage = 8
	/// <summary>
	/// 体当たりの威力を取得する。
	/// </summary>
	int GetBodyDamage() const
	{
		return GetBodyDamageValue();
	}

	// 弾との衝突
	/// <summary>
	/// 移動区間と対象の当たり判定を調べる。
	/// </summary>
	bool IsHit(const Vector3& start, const Vector3& end, float bulletRadius) const;

	// Tankとの衝突
	/// <summary>
	/// 対象が接触しているか判定する。
	/// </summary>
	bool IsTouch(const Vector3& center, float radius) const;

	/// <summary>
	/// ダメージを受けてHPを減らす。
	/// </summary>
	void TakeDamage(float damage, bool giveReward = true, bool allowConversion = false);
	bool TryConvertToDrone();
	bool CanRecruitAsDrone(float damage) const;
	void ConsumeForDrone();

private:
	// Diep.io Square
	static const int MAX_HP = 10;

	static const int BODY_DAMAGE = 8;

private:
	/// <summary>
	/// 体当たりの威力を取得する。
	/// </summary>
	int GetBodyDamageValue() const;
	/// <summary>
	/// 多角形と移動区間の命中を判定する。
	/// </summary>
	bool IsPolygonHit(const Vector3& start, const Vector3& end, float radius) const;
	/// <summary>
	/// 多角形との接触を判定する。
	/// </summary>
	bool IsPolygonTouch(const Vector3& center, float radius) const;
	Type m_type = Type::Square;
	bool m_rare = false;

	/// <summary>
	/// 漂流・回転・押し戻しによる移動を更新する。
	/// </summary>
	void UpdateMotion(float deltaTime);
	/// <summary>
	/// 座標を当たり判定用の空間へ変換する。
	/// </summary>
	Vector3 ToCollisionSpace(const Vector3& point) const;

	float m_driftAngle = 0.0f;
	float m_driftSpeed = 0.0f;
	float m_turnSpeed = 0.0f;
	float m_rotationAngle = 0.0f;
	float m_spinSpeed = 0.0f;
	Vector3 m_pushVelocity = Vector3::Zero;

	Vector3 m_position = Vector3::Zero;
	Vector3 m_spawnPosition = Vector3::Zero;
	bool m_hasZoneSpawn = false;
	std::uintptr_t m_crasherTarget = 0;

	// 弾の倍率による小数ダメージを、表示値への丸めと分離して保持する。
	double m_hp = MAX_HP;
	double m_damageFreeTime = 0.0;
	void UpdateRecovery(float deltaTime);
	Vector3 GetCrasherVelocity(float deltaTime);

	float m_respawnTimer = 0.0f;
};
