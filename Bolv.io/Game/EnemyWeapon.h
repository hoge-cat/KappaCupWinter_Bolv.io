#pragma once
#include "SprayerShotPattern.h"
#include <array>

class Enemy;
class EnemyBullet;
class ShapeBox;

/// <summary>
/// 敵戦車の射撃を処理する。
/// </summary>
class EnemyWeapon
{
public:
	/// <summary>
	/// 毎フレームの処理を更新する。
	/// </summary>
	void Update(Enemy& enemy, const Vector3& position, const Vector3& direction, bool hasTarget, bool firePrimary);
	bool IsPrimaryReady(float deltaTime) const { return m_remainingTime <= deltaTime; }
	bool TryConvertShape(Enemy& enemy, ShapeBox& shape, float damage);
	const std::array<Vector3, 5>& GetTurretDirections() const { return m_turretDirections; }

private:
	/// <summary>
	/// 弾を生成して初期状態を設定する。
	/// </summary>
	/// <param name="muzzleDistanceMultiplier">砲身先端に合わせる発射位置の倍率。</param>
	EnemyBullet* Fire(Enemy& enemy, const Vector3& position, const Vector3& direction, float sideOffset = 0.0f,
	          float spreadAngleDeg = 0.0f, float damageMultiplier = 1.0f, float bulletScaleMultiplier = 1.0f,
	          float muzzleDistanceMultiplier = 1.0f);
	void UpdateSpecialWeapons(Enemy& enemy, const Vector3& position, const Vector3& direction, float deltaTime, bool hasTarget);
	void UpdateDrones(Enemy& enemy, const Vector3& position, const Vector3& direction, float deltaTime);
	void UpdateTurrets(Enemy& enemy, const Vector3& position, const Vector3& direction, float deltaTime);
	std::array<Vector3, 5> m_turretDirections{
	    Vector3::Zero, Vector3::Zero, Vector3::Zero, Vector3::Zero, Vector3::Zero};
	std::array<float, 5> m_turretReload{};
	float m_trapReload = 0.0f;
	float m_droneReload = 0.0f;
	float m_sideReload = 0.0f;
	int m_droneSpawner = 0;
	float m_dronePatrolAngle = 0.0f;

private:
	float m_remainingTime = 0.0f;
	int m_patternStep = 0;

	// Twin左右交互。
	bool m_twinFireLeft = true;

	SprayerShotPattern m_sprayerPattern;
};
