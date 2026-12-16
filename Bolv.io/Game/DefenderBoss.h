#pragma once
#include <array>
#include "MuzzleSmoke.h"

class Player;

// 出現から撃破までを管理する。通常敵の進化・ビルド処理には依存しない。
/// <summary>
/// Defenderの出現・移動・攻撃・撃破を管理する。
/// </summary>
class DefenderBoss : public IGameObject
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

	/// <summary>
	/// ボスが戦闘中か判定する。
	/// </summary>
	bool IsFighting() const
	{
		return m_state == State::Fighting;
	}

	/// <summary>
	/// 座標を取得する。
	/// </summary>
	const Vector3& GetPosition() const
	{
		return m_position;
	}

	/// <summary>
	/// ボス出現の処理が始まっているか判定する。
	/// </summary>
	bool HasEncounterStarted() const
	{
		return m_state != State::Waiting;
	}

	/// <summary>
	/// クリア画面へ移れる状態か判定する。
	/// </summary>
	bool IsDefeated() const { return m_state == State::Defeated; }

	bool IsClearReady() const
	{
		return m_state == State::Defeated && m_defeatTimer <= 0;
	}

	/// <summary>
	/// 弾とボスの命中を判定し、ダメージを反映する。
	/// </summary>
	static bool HitByProjectile(const Vector3& start, const Vector3& end, float radius, float damage,
	                            float& penetration);

private:
	enum class State
	{
		Waiting,
		Warning,
		Fighting,
		Defeated
	};
	/// <summary>
	/// ボス出現前の警告を開始する。
	/// </summary>
	void BeginWarning(const Player& player);
	/// <summary>
	/// ボスの戦闘中の処理を行う。
	/// </summary>
	void UpdateFight(Player& player, float deltaTime);
	void UpdateDefeat(float deltaTime);
	/// <summary>
	/// モデルの位置と回転を更新する。
	/// </summary>
	void UpdateModels();
	/// <summary>
	/// 図形との接触を処理する。
	/// </summary>
	void UpdateShapeContact(float deltaTime);
	/// <summary>
	/// 弾を生成して初期状態を設定する。
	/// </summary>
	void Fire(const Vector3& position, const Vector3& direction, bool trap);
	/// <summary>
	/// ダメージを受けてHPを減らす。
	/// </summary>
	void TakeDamage(float damage);
	/// <summary>
	/// 移動区間と対象の当たり判定を調べる。
	/// </summary>
	bool IsHit(const Vector3& start, const Vector3& end, float radius) const;
	static constexpr int MAX_HP = 500;
	State m_state = State::Waiting;
	Vector3 m_position = Vector3::Zero;
	Vector3 m_velocity = Vector3::Zero;
	std::array<float, 3> m_recoil = {};
	MuzzleSmoke m_muzzleSmoke;
	float m_rotation = 0, m_warningTimer = 0, m_trapTimer = 1;
	float m_contactTimer = 0, m_defeatTimer = 0, m_flash = 0, m_regenerationDelayRemaining = 0;
	// 弾の倍率による小数ダメージを、表示値への丸めと分離して保持する。
	double m_hp = MAX_HP;
	std::array<float, 3> m_shotTimers = {0, 0.22f, 0.44f};
	std::array<Vector3, 3> m_turretPositions;
	ModelRender m_body;
	std::array<ModelRender, 3> m_turrets, m_turretBarrels, m_launchers;
	ModelRender m_bullets, m_traps;
	std::array<int, 2> m_previousProjectileCounts = {};
	int m_nextDefeatBurst = 0;
	SpriteRender m_barBackground, m_barFill, m_warningPanel;
	std::array<SpriteRender, 4> m_warningGlow;
	std::array<SpriteRender, 4> m_warningFrame;
	SpriteRender m_defeatDimmer, m_defeatAccent;
	FontRender m_defeatHeading;
	FontRender m_name, m_warning, m_warningHint;
};
