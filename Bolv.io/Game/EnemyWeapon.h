#pragma once

class Enemy;

/// <summary>
/// 敵戦車の射撃を処理する。
/// </summary>
class EnemyWeapon
{
public:
	/// <summary>
	/// 毎フレームの処理を更新する。
	/// </summary>
	void Update(Enemy& enemy, const Vector3& position, const Vector3& direction);

private:
	/// <summary>
	/// 弾を生成して初期状態を設定する。
	/// </summary>
	void Fire(Enemy& enemy, const Vector3& position, const Vector3& direction, float sideOffset = 0.0f,
	          float spreadAngleDeg = 0.0f, float damageMultiplier = 1.0f, float bulletScaleMultiplier = 1.0f);

private:
	float m_remainingTime = 0.0f;

	// Twin左右交互。
	bool m_twinFireLeft = true;

	// Sprayerの発射サイクル。
	// false:
	// 大弾1発
	// true:
	// 大弾＋小弾
	bool m_sprayerSecondShot = false;
};