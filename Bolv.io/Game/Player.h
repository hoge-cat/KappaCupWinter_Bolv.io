#pragma once
#include "ControllerInput.h"
#include "ArenaBounds.h"

#include "TankVisual.h"
#include "TankWeapon.h"
#include "PlayerProgress.h"
#include "PlayerHealth.h"
#include "PlayerContact.h"
#include "PlayerStats.h"
#include "PlayerEvolution.h"
#include "AudioManager.h"
#include "MuzzleSmoke.h"
#include "PlayerGrowthEffect.h"
#include "BulletImpact.h"

/// <summary>
/// プレイヤー戦車の入力・移動・成長・戦闘を管理する。
/// </summary>
class Player : public IGameObject
{
public:
	/// <summary>
	/// 初期化する。
	/// </summary>
	bool Start();

	/// <summary>
	/// 発射に合わせて反動と演出を開始する。
	/// </summary>
	void NotifyShotFired(const Vector3& muzzlePosition, const Vector3& direction, float bulletSizeMultiplier = 1.0f,
	                     float shotRecoilMultiplier = 1.0f);

	/// <summary>
	/// 毎フレームの処理を更新する。
	/// </summary>
	void Update();
	/// <summary>
	/// ポーズ解除時の入力状態を初期化する。
	/// </summary>
	void ResetInputAfterPause();
	bool IsCloaked() const
	{
		return !m_health.IsDead() && PlayerEvolution::CanCloak(m_evolution.GetCurrentClass()) &&
		       m_cloakTime >= GetCloakDuration();
	}

	/// <summary>
	/// 画面へ描画する。
	/// </summary>
	void Render(RenderContext& rc);

	/// <summary>
	/// 座標を取得する。
	/// </summary>
	const Vector3& GetPosition() const
	{
		return m_position;
	}

	/// <summary>
	/// 照準方向を取得する。
	/// </summary>
	const Vector3& GetAimDirection() const
	{
		return m_aimDirection;
	}
	bool IsAutoSpinEnabled() const { return m_autoSpin; }

	/// <summary>
	/// レベルに応じた拡大率を取得する。
	/// </summary>
	float GetLevelScale() const
	{
		return TankStatsFormula::GetLevelScale(m_progress.GetLevel());
	}

	/// <summary>
	/// 当たり判定の半径を取得する。
	/// </summary>
	float GetCollisionRadius() const
	{
		return 20.0f * GetLevelScale();
	}

	/// <summary>
	/// 経験値を加算し、レベルアップを判定する。
	/// </summary>
	void AddExperience(int amount)
	{
		if (m_health.IsDead())
		{
			return;
		}

		m_progress.AddExperience(amount);
	}

	/// <summary>
	/// 経験値とレベルの管理情報を取得する。
	/// </summary>
	const PlayerProgress& GetProgress() const
	{
		return m_progress;
	}

	/// <summary>
	/// 能力値の管理情報を取得する。
	/// </summary>
	const PlayerStats& GetStats() const
	{
		return m_stats;
	}

	/// <summary>
	/// 弾の威力を取得する。
	/// </summary>
	int GetBulletDamage() const
	{
		return m_stats.GetBulletDamageValue();
	}

	/// <summary>
	/// 発射間隔を取得する。
	/// </summary>
	float GetReloadInterval() const
	{
		return m_stats.GetReloadInterval();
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
	/// 体当たりの威力を取得する。
	/// </summary>
	int GetBodyDamage() const
	{
		return GetBodyDamageVsShape();
	}

	/// <summary>
	/// 図形に対する体当たりの威力を取得する。
	/// </summary>
	int GetBodyDamageVsShape() const
	{
		return m_stats.GetBodyDamageVsShape(GetBodyDamageBonusLevels());
	}

	/// <summary>
	/// 戦車に対する体当たりの威力を取得する。
	/// </summary>
	int GetBodyDamageVsTank() const
	{
		return m_stats.GetBodyDamageVsTank(GetBodyDamageBonusLevels());
	}

	/// <summary>
	/// 弾に対する体当たりの威力を取得する。
	/// </summary>
	int GetBodyDamageVsProjectile() const
	{
		return m_stats.GetBodyDamageVsProjectile(GetBodyDamageBonusLevels());
	}

	/// <summary>
	/// HPの管理情報を取得する。
	/// </summary>
	const PlayerHealth& GetHealth() const
	{
		return m_health;
	}
	bool IsInvincible() const { return m_invincible; }
	void SetInvincible(bool enabled) { m_invincible = enabled; }
	void RaiseInspectionLevel(int targetLevel);

	/// <summary>
	/// ダメージを受けてHPを減らす。
	/// </summary>
	void TakeDamage(float damage)
	{
		if (m_invincible)
			return;
		const bool wasAlive = !m_health.IsDead();
		constexpr float STALKER_REVEAL_DAMAGE_RATIO = 0.05f;
		const float revealDamage = m_health.GetMaxHP() * STALKER_REVEAL_DAMAGE_RATIO;
		if (wasAlive && damage > 0 &&
		    (m_evolution.GetCurrentClass() != PlayerEvolution::Stalker || damage >= revealDamage))
			m_cloakTime = 0;
		const auto previousHp = m_health.GetHP();
		m_health.TakeDamage(damage);
		if (m_health.GetHP() < previousHp)
			ControllerInput::VibrateOnHit();
		if (wasAlive && m_health.IsDead())
		{
			BulletImpact::EmitDestruction(m_position + Vector3(0, 30 * GetLevelScale(), 0), GetLevelScale(),
			                              Vector4(0.15f, 0.72f, 0.95f, 1));
		}
	}

	/// <summary>
	/// 押し戻しの速度を加える。
	/// </summary>
	void AddKnockback(const Vector3& direction, float power)
	{
		Vector3 knockbackDirection = direction;

		knockbackDirection.y = 0.0f;

		const float lengthSquared =
		    knockbackDirection.x * knockbackDirection.x + knockbackDirection.z * knockbackDirection.z;

		if (lengthSquared <= 0.0001f)
		{
			return;
		}

		knockbackDirection.Normalize();

		m_moveSpeed.x += knockbackDirection.x * power;

		m_moveSpeed.z += knockbackDirection.z * power;
	}

	/// <summary>
	/// スコアを加算する。
	/// </summary>
	void AddScore(int amount)
	{
		if (m_health.IsDead())
		{
			return;
		}

		AddExperience(amount);
	}

	/// <summary>
	/// スコアを取得する。
	/// </summary>
	int GetScore() const
	{
		// スコアと経験値を別々に加算せず、累計経験値を表示する。
		return m_progress.GetTotalExperience();
	}

	/// <summary>
	/// 強化条件を確認して能力を強化する。
	/// </summary>
	int GetMaxUpgradeLevel(PlayerStats::StatType type) const
	{
		const auto tankClass = m_evolution.GetCurrentClass();
		return tankClass == PlayerEvolution::AutoSmasher ? 10 :
		       m_stats.GetMaxLevel(type, PlayerEvolution::HasRamOnlyUpgrades(tankClass));
	}

	bool UpgradeStat(PlayerStats::StatType type)
	{
		if (m_progress.GetUpgradePoints() <= 0)
		{
			return false;
		}

		const int maxLevel = GetMaxUpgradeLevel(type);

		if (m_stats.GetLevel(type) >= maxLevel)
		{
			return false;
		}

		if (!m_stats.Upgrade(type, maxLevel))
		{
			return false;
		}

		m_progress.UseUpgradePoint();

		// Max Healthを強化した場合
		if (type == PlayerStats::MaxHealth)
		{
			m_health.SetMaxHP(m_stats.GetMaxHealthValue(m_progress.GetLevel()));
		}

		if (auto* audio = FindGO<AudioManager>("audioManager"))
		{
			audio->PlayUpgradeSE();
		}

		return true;
	}

	/// <summary>
	/// 進化の管理情報を取得する。
	/// </summary>
	const PlayerEvolution& GetEvolution() const
	{
		return m_evolution;
	}

	/// <summary>
	/// 変更可能な進化の管理情報を取得する。
	/// </summary>
	PlayerEvolution& GetEvolutionMutable()
	{
		return m_evolution;
	}

private:
	int GetBodyDamageBonusLevels() const
	{
		return m_evolution.GetCurrentClass() == PlayerEvolution::Spike ? 2 : 0;
	}

	/// <summary>
	/// 移動量と座標を更新する。
	/// </summary>
	void Move();

	/// <summary>
	/// 進化に伴う能力の変更を反映する。
	/// </summary>
	void HandleEvolutionStatChanges();

private:
	TankVisual m_tankVisual;
	MuzzleSmoke m_muzzleSmoke;
	PlayerGrowthEffect m_growthEffect;

	TankWeapon m_tankWeapon;

	CharacterController m_charaCon;

	PlayerProgress m_progress;

	PlayerHealth m_health;

	PlayerContact m_contact;

	PlayerStats m_stats;

	PlayerEvolution m_evolution;

	PlayerEvolution::TankClass m_previousTankClass = PlayerEvolution::Basic;

	bool m_invincible = false;

	Vector3 m_position = Vector3(0.0f, 50.0f, ArenaBounds::PLAYER_SPAWN_Z);

	Vector3 m_moveSpeed = Vector3::Zero;

	float GetCloakDuration() const
	{
		return m_evolution.GetCurrentClass() == PlayerEvolution::Stalker ? 1.0f : 2.0f;
	}
	float m_cloakTime = 0;
	float m_cloakOpacity = 1.0f;
	bool m_autoSpin = false;
	bool m_autoSpinKeyHeld = false;
	Vector3 m_aimDirection = Vector3(0.0f, 0.0f, 1.0f);
};
