#pragma once
#include <array>
#include <vector>
#include <cstdint>
#include "SprayerShotPattern.h"
#include "PlayerEvolution.h"

class Player;
class Bullet;

// 自機の射撃を管理する。
/// <summary>
/// プレイヤー戦車の種類に応じた射撃を処理する。
/// </summary>
class TankWeapon
{
public:
	/// <summary>
	/// ポーズ解除時の入力状態を初期化する。
	/// </summary>
	void ResetInputAfterPause()
	{
		m_waitForFireRelease = true;
		m_triAngleHoldTime = 0.0f;
		m_hunterSecondShotPending = false;
		m_hunterSecondShotRemainingTime = 0.0f;
	}

	/// <summary>
	/// 毎フレームの処理を更新する。
	/// </summary>
	void Update(const Vector3& playerPosition, const Vector3& aimDirection);
	const Vector3& GetAutoTurretDirection() const { return m_autoTurretDirection; }

	const std::array<Vector3, 5>& GetPeripheralTurretDirections() const { return m_peripheralTurretDirections; }

private:
	void FireSpreadShot(const Vector3& position, const Vector3& direction);
	static float GetMegaTrapperDamage(int level);
	static int GetMegaTrapperPenetration(int level);
	static float GetAutoGunnerTurretDamage(int level);
	static float GetAutoTrapperTurretDamage(int level);
	static float GetAutoSmasherTurretDamage(int level, int maxLevel);
	struct DroneDeployment
	{
		int spawnerCount;
		float damage;
		float speed;
		float reloadAtZero;
	};
	static DroneDeployment GetDroneDeployment(PlayerEvolution::TankClass tankClass);
	static DroneDeployment GetOverseerDroneDeployment();
	static DroneDeployment GetOverlordDroneDeployment();
	static DroneDeployment GetManagerDroneDeployment();
	static DroneDeployment GetHybridDroneDeployment();
	static DroneDeployment GetOvertrapperDroneDeployment();
	static Vector3 GetHybridDroneStandbyOffset(const Vector3& direction, int slot);
	static void GetNecromancerDroneCommandSlot(int slot, int& column, float& depth);
	static int GetNecromancerPatrolRingSize();

	struct ProjectileModifiers
	{
		float damage;
		float penetration;
		float speed;
	};
	ProjectileModifiers GetProjectileModifiers(PlayerEvolution::TankClass tankClass) const;
	static ProjectileModifiers GetTwinProjectileModifiers();
	static ProjectileModifiers GetTripleShotProjectileModifiers();
	static ProjectileModifiers GetMachineGunProjectileModifiers();
	static float GetMachineGunReloadInterval(int reloadLevel);
	static ProjectileModifiers GetGunnerTrapperProjectileModifiers();
	static float GetGunnerTrapperRearInterval(int reloadLevel);
	static ProjectileModifiers GetGunnerProjectileModifiers();
	static ProjectileModifiers GetAutoGunnerProjectileModifiers();
	static ProjectileModifiers GetSkimmerProjectileModifiers();
	static ProjectileModifiers GetRocketeerProjectileModifiers();
	static ProjectileModifiers GetDestroyerProjectileModifiers();
	static ProjectileModifiers GetAnnihilatorProjectileModifiers();
	static ProjectileModifiers GetQuadTankProjectileModifiers();
	void UpdateFactoryDrones(const Player& player, const Vector3& center, const Vector3& direction,
                                      const Vector3& target, float deltaTime, bool steer, bool repel, bool targetInRange,
                                      float COMMAND_DISTANCE);
	void UpdateBattleshipDrones(const Player& player, const Vector3& center, const Vector3& direction,
                                      const Vector3& target, float deltaTime, bool steer, bool repel, bool targetInRange,
                                      float COMMAND_DISTANCE, float DEFENSE_RANGE);

	void FireGunner(const Vector3& playerPosition, const Vector3& aimDirection, PlayerEvolution::TankClass tankClass);
	void FireDestroyer(const Vector3& playerPosition, const Vector3& aimDirection);
	void FireAnnihilator(const Vector3& playerPosition, const Vector3& aimDirection);
	void FireRocketeer(const Vector3& playerPosition, const Vector3& aimDirection);
	void FireSkimmer(const Vector3& playerPosition, const Vector3& aimDirection);
	void UpdateRearPropulsion(const Player& player, const Vector3& playerPosition, const Vector3& aimDirection,
	                          float deltaTime, bool fireHeld, PlayerEvolution::TankClass tankClass);
	void ConfigureRocketeerPayload(const Player& player, Bullet& bullet);
	void ConfigureSkimmerPayload(const Player& player, Bullet& bullet);

	struct PeripheralTarget
	{
		Vector3 position;
		std::uintptr_t id;
		bool shape;
		float distanceSquared;
		int assigned;
	};
	std::vector<PeripheralTarget> m_peripheralTargetsScratch;

	/// <summary>Twin系の最終進化の砲身から発射する。</summary>
	void FireTwinEvolution(const Vector3& position, const Vector3& direction, PlayerEvolution::TankClass tankClass);
	int m_tripletStep = 0;
	int m_hunterEvolutionStep = 0;
	int m_gunnerStep = 0;
	int m_triTrapperStep = 0;
	float m_triAngleHoldTime = 0.0f;
	float m_triAngleRearReload = 0.0f;
	float m_fighterSideReload = 0.0f;
	void UpdateDrones(const Player& player, const Vector3& position, const Vector3& direction, float deltaTime,
	                  bool steer = false, bool repel = false);
	float m_dronePatrolAngle = 0.0f;
	bool m_autoFire = false;
	bool m_autoFireKeyHeld = false;
	float m_battleshipReload[2] = {};
	float m_droneReload = 0.0f;
	void UpdateAutoTurret(Player& player, const Vector3& position, const Vector3& forward, float deltaTime);
	void UpdatePeripheralTurrets(const Player& player, const Vector3& position, const Vector3& aim, float dt, bool manual, int count);
	std::array<Vector3, 5> m_peripheralTurretDirections{{Vector3::Zero, Vector3::Zero, Vector3::Zero, Vector3::Zero, Vector3::Zero}};
	std::array<float, 5> m_peripheralTurretReload{};
	std::array<std::uintptr_t, 5> m_peripheralTargets{};
	std::array<Vector3, 5> m_peripheralTargetPositions{{Vector3::Zero, Vector3::Zero, Vector3::Zero, Vector3::Zero, Vector3::Zero}};
	Vector3 m_autoTurretDirection = Vector3::AxisZ;
	float m_autoTurretReload = 0.0f;
	std::uintptr_t m_autoTurretTarget = 0;
	float m_gunnerTrapRemaining = 0.0f;
	// Octo Tankの十字砲身と斜め砲身を交互に切り替える。
	bool m_octoDiagonalNext = false;
	// Triple Twinの3組の砲身で、同じ側を同時に撃つ。
	bool m_tripleTwinRightNext = false;
	bool m_waitForFireRelease = false;
	SprayerShotPattern m_sprayerPattern;

	/// <summary>
	/// Sprayerの発射可能な大小の砲身から弾を生成する。
	/// </summary>
	void FireSprayer(const Vector3& position, const Vector3& direction, int reloadLevel);

	// 共通Bullet生成
	// sideOffset
	//  0 = 中央
	// -値 = 左
	// +値 = 右
	// angleOffsetDeg
	//    0 = 正面
	//  -90 = 左
	//   90 = 右
	//  180 = 後方
	// bulletSizeMultiplier
	// Bulletモデルサイズ倍率。
	// muzzleDistanceMultiplier
	// 砲口位置倍率。
	/// <summary>
	/// 弾を生成して初期状態を設定する。
	/// </summary>
	/// <param name="shotDamageMultiplier">砲身ごとの威力・弾相殺威力の倍率。</param>
	void Fire(const Vector3& playerPosition, const Vector3& aimDirection, float sideOffset, float angleOffsetDeg,
	          float bulletSizeMultiplier = 1.0f, float muzzleDistanceMultiplier = 1.0f,
	          float shotDamageMultiplier = 1.0f, float shotRecoilMultiplier = 1.0f);

	/// <summary>
	/// 基本戦車の砲身から弾を発射する。
	/// </summary>
	void FireBasic(const Vector3& playerPosition, const Vector3& aimDirection);

	/// <summary>
	/// Twinの砲身から弾を発射する。
	/// </summary>
	void FireTwin(const Vector3& playerPosition, const Vector3& aimDirection);

	/// <summary>
	/// Twinの発射間隔の倍率を取得する。
	/// </summary>
	float GetTwinReloadMultiplier() const;

	/// <summary>
	/// Triple Shotの砲身から弾を発射する。
	/// </summary>
	void FireTripleShot(const Vector3& playerPosition, const Vector3& aimDirection);

	/// <summary>
	/// Triple Shotの発射間隔の倍率を取得する。
	/// </summary>
	float GetTripleShotReloadMultiplier() const;

	/// <summary>
	/// Quad Tankの砲身から弾を発射する。
	/// </summary>
	void FireQuadTank(const Vector3& playerPosition, const Vector3& aimDirection);

	/// <summary>
	/// Twin Flankの砲身から弾を発射する。
	/// </summary>
	void FireTwinFlank(const Vector3& playerPosition, const Vector3& aimDirection);

	/// <summary>
	/// Twin Flankの発射間隔の倍率を取得する。
	/// </summary>
	float GetTwinFlankReloadMultiplier() const;

	/// <summary>
	/// Twin Flankの弾の威力の倍率を取得する。
	/// </summary>
	float GetTwinFlankBulletDamageMultiplier() const;

	/// <summary>
	/// Twin Flankの弾の貫通力の倍率を取得する。
	/// </summary>
	float GetTwinFlankBulletPenetrationMultiplier() const;

	/// <summary>
	/// Sniperの砲身から弾を発射する。
	/// </summary>
	void FireSniper(const Vector3& playerPosition, const Vector3& aimDirection);

	/// <summary>
	/// Sniperの弾速の倍率を取得する。
	/// </summary>
	float GetSniperBulletSpeedMultiplier() const;

	/// <summary>
	/// Sniperの砲口位置の倍率を取得する。
	/// </summary>
	float GetSniperMuzzleDistanceMultiplier() const;

	/// <summary>
	/// Assassinの砲身から弾を発射する。
	/// </summary>
	void FireAssassin(const Vector3& playerPosition, const Vector3& aimDirection);

	/// <summary>
	/// Assassinの弾速の倍率を取得する。
	/// </summary>
	float GetAssassinBulletSpeedMultiplier() const;

	/// <summary>
	/// Assassinの砲口位置の倍率を取得する。
	/// </summary>
	float GetAssassinMuzzleDistanceMultiplier() const;

	/// <summary>
	/// Hunterの砲身から弾を発射する。
	/// </summary>
	void FireHunter(const Vector3& playerPosition, const Vector3& aimDirection);

	/// <summary>
	/// Hunterの2発目の弾を発射する。
	/// </summary>
	void FireHunterSecondShot(const Vector3& playerPosition, const Vector3& aimDirection);

	/// <summary>
	/// Hunterの2発目までの待ち時間を取得する。
	/// </summary>
	float GetHunterSecondShotDelay() const;
	static float GetHunterReloadInterval(int reloadLevel);

	/// <summary>
	/// Hunterの弾速の倍率を取得する。
	/// </summary>
	float GetHunterBulletSpeedMultiplier() const;

	/// <summary>
	/// Hunterの弾の威力の倍率を取得する。
	/// </summary>
	float GetHunterBulletDamageMultiplier() const;

	/// <summary>
	/// Trapperの砲身から弾を発射する。
	/// </summary>
	void FireTrapper(const Vector3& playerPosition, const Vector3& aimDirection, bool rearTrap = false);

	/// <summary>
	/// Trapperの発射間隔を取得する。
	/// </summary>
	float GetTrapperReloadInterval(int reloadLevel, bool mega) const;
	float GetStandardTrapReloadInterval(int reloadLevel) const;

	/// <summary>
	/// Machine Gunの砲身から弾を発射する。
	/// </summary>
	void FireMachineGun(const Vector3& playerPosition, const Vector3& aimDirection);

	/// <summary>
	/// Flank Guardの砲身から弾を発射する。
	/// </summary>
	void FireFlankGuard(const Vector3& playerPosition, const Vector3& aimDirection);

private:
	// Basic
	float m_fireInterval = 0.5f;

	float m_remainingTime = 0.0f;

	// Twin
	// 左右交互発射。
	bool m_twinFireLeft = true;

	// Twin Flank
	// 前後のTwinを同じタイミングで撃ち、
	// 左右を交互に切り替える。
	bool m_twinFlankFireLeft = true;

	// Hunter
	// 1発目の小さい弾を撃ったあと、
	// 少し遅れて2発目を撃つ。
	bool m_hunterSecondShotPending = false;

	float m_hunterSecondShotRemainingTime = 0.0f;
};
