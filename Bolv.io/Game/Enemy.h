#pragma once
#include <cmath>

#include "EnemyWeapon.h"
#include "EnemyMovement.h"
#include "EnemyContact.h"
#include "EnemyStats.h"
#include "PlayerHealth.h"
#include "EnemyEvolution.h"
#include "EnemyTargeting.h"

class Player;

/// <summary>
/// 敵戦車の能力・移動・戦闘を管理する。
/// </summary>
class Enemy : public IGameObject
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

	// 初期設定
	/// <summary>
	/// 生成時のレベルと能力配分を設定する。
	/// </summary>
	void Configure(int level, EnemyEvolution::BuildType buildType);
	void ConfigureForInspection(PlayerEvolution::TankClass tank, bool ram);

	/// <summary>敵が持っている累計スコアを取得する。</summary>
	int GetScore() const
	{
		return m_score;
	}

	/// <summary>レベル設定時の基礎スコアに、図形や戦車の撃破報酬を加える。</summary>
	void AddScore(int amount)
	{
		if (amount > 0 && !IsDead())
			m_score += amount;
	}

	/// <summary>この敵を倒した場合に得られる経験値・スコアを取得する。</summary>
	int GetExperienceReward() const;

	// ダメージ
	/// <summary>
	/// ダメージを受けてHPを減らす。
	/// </summary>
	void TakeDamage(float damage, bool rewardPlayer = true);
	bool TryConvertShape(class ShapeBox& shape, float damage) { return m_weapon.TryConvertShape(*this, shape, damage); }
	const Vector3& GetTargetPosition() const { return m_targeting.GetTargetPosition(); }
	bool HasWeaponTarget() const { return m_targeting.HasTarget() && !m_targeting.IsTargetProjectile(); }
	bool IsCloaked() const { return m_cloakOpacity <= 0.0f; }
	float GetCloakOpacity() const { return m_cloakOpacity; }
	bool CanRecruitMoreSquares() const;
	void Reveal() { m_cloakTime = 0.0f; }
	const std::array<Vector3, 5>& GetTurretDirections() const { return m_weapon.GetTurretDirections(); }

	/// <summary>
	/// 現在HPの表示値を取得する。
	/// </summary>
	int GetHP() const
	{
		return m_health.GetHP();
	}

	/// <summary>
	/// 最大HPを取得する。
	/// </summary>
	int GetMaxHP() const
	{
		return m_health.GetMaxHP();
	}

	/// <summary>
	/// HPが0になっているか判定する。
	/// </summary>
	bool IsDead() const
	{
		return m_health.IsDead();
	}

	/// <summary>
	/// 現在のレベルを取得する。
	/// </summary>
	int GetLevel() const
	{
		return m_level;
	}

	/// <summary>
	/// 戦車の種類を取得する。
	/// </summary>
	EnemyEvolution::TankClass GetTankClass() const
	{
		return m_evolution.GetTankClass();
	}

	/// <summary>
	/// 能力配分の種類を取得する。
	/// </summary>
	EnemyEvolution::BuildType GetBuildType() const
	{
		return m_evolution.GetBuildType();
	}

	/// <summary>
	/// 能力値の管理情報を取得する。
	/// </summary>
	const EnemyStats& GetStats() const
	{
		return m_stats;
	}

	/// <summary>
	/// 戦車に対する体当たりの威力を取得する。
	/// </summary>
	int GetBodyDamageVsTank() const
	{
		return TankStatsFormula::GetBodyDamageVsTank(m_stats.GetLevel(EnemyStats::BodyDamage), GetTankClass() == PlayerEvolution::Spike ? 2 : 0);
	}

	/// <summary>
	/// 図形に対する体当たりの威力を取得する。
	/// </summary>
	int GetBodyDamageVsShape() const
	{
		return TankStatsFormula::GetBodyDamageVsShape(m_stats.GetLevel(EnemyStats::BodyDamage), GetTankClass() == PlayerEvolution::Spike ? 2 : 0);
	}

	/// <summary>
	/// 弾に対する体当たりの威力を取得する。
	/// </summary>
	int GetBodyDamageVsProjectile() const
	{
		return TankStatsFormula::GetBodyDamageVsProjectile(m_stats.GetLevel(EnemyStats::BodyDamage), GetTankClass() == PlayerEvolution::Spike ? 2 : 0);
	}

	/// <summary>
	/// 弾の威力を取得する。
	/// </summary>
	int GetBulletDamage() const
	{
		return m_stats.GetBulletDamageValue();
	}

	/// <summary>
	/// 弾速を取得する。
	/// </summary>
	float GetBulletSpeed() const
	{
		return m_stats.GetBulletSpeedValue();
	}

	/// <summary>
	/// 弾の貫通力を取得する。
	/// </summary>
	int GetBulletPenetration() const
	{
		return m_stats.GetBulletPenetrationValue();
	}

	/// <summary>
	/// 弾同士の衝突威力を取得する。
	/// </summary>
	int GetBulletCollisionDamage() const
	{
		return m_stats.GetBulletCollisionDamageValue();
	}

	/// <summary>
	/// 発射間隔を取得する。
	/// </summary>
	float GetReloadInterval() const
	{
		return m_stats.GetReloadInterval();
	}

	/// <summary>
	/// レベルに応じた拡大率を取得する。
	/// </summary>
	float GetLevelScale() const;

	/// <summary>
	/// 当たり判定の半径を取得する。
	/// </summary>
	float GetCollisionRadius() const
	{
		return 30.0f * GetLevelScale();
	}

	/// <summary>
	/// 押し戻しの速度を加える。
	/// </summary>
	void AddKnockback(const Vector3& direction, float power)
	{
		m_movement.AddKnockback(direction, power);
	}

	/// <summary>
	/// 移動区間と対象の当たり判定を調べる。
	/// </summary>
	bool IsHit(const Vector3& start, const Vector3& end, float bulletRadius) const;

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
	/// 移動方法を設定する。
	/// </summary>
	void SetMoveType(EnemyMoveType type)
	{
		m_moveType = type;
	}

	/// <summary>
	/// 移動方法を取得する。
	/// </summary>
	EnemyMoveType GetMoveType() const
	{
		return m_moveType;
	}

	/// <summary>
	/// 周回する向きを設定する。
	/// </summary>
	void SetOrbitDirection(bool clockwise)
	{
		m_movement.SetOrbitDirection(clockwise);
	}

	/// <summary>
	/// 進行方向を取得する。
	/// </summary>
	const Vector3& GetDirection() const
	{
		return m_direction;
	}

private:
	/// <summary>
	/// 移動量と座標を更新する。
	/// </summary>
	void Move();
	void InitializeStatsAndMovement(int level);
	void UpdateCombatMovement(float deltaTime, float maxAimError, float aimChangeInterval);
	bool m_firePrimary = false;
	float m_combatSpin = 0.0f;
	float m_heavyRetreatTime = 0.0f;

	// ステータスポイント配分
	/// <summary>
	/// レベルと配分方針に応じて能力を設定する。
	/// </summary>
	void BuildStats();

	/// <summary>
	/// レベルまでに獲得できる強化ポイントを計算する。
	/// </summary>
	int CalculateUpgradePointCount() const;

	/// <summary>
	/// 能力を強化する順番を決める。
	/// </summary>


private:
	Player* m_player = nullptr;

	Vector3 m_position = Vector3(300.0f, 0.0f, 500.0f);

	Vector3 m_direction = Vector3(0.0f, 0.0f, -1.0f);

	int m_level = 1;
	int m_score = 0;

	EnemyStats m_stats;

	EnemyEvolution m_evolution;

	EnemyMovement m_movement;

	EnemyMoveType m_moveType = EnemyMoveType::Chase;

	// ターゲット選択
	EnemyTargeting m_targeting;
	float m_cloakTime = 0.0f;
	float m_cloakOpacity = 1.0f;

	EnemyWeapon m_weapon;

	EnemyContact m_contact;

	// プレイヤーと同じHP管理を使い、回復量・無被弾時間・死亡判定をそろえる。
	PlayerHealth m_health;
};
