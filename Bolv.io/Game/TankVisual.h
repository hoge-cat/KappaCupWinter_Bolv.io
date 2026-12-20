#pragma once

#include "PlayerEvolution.h"
#include <array>

// 戦車の見た目を管理する。
/// <summary>
/// 戦車の本体・砲身・反動を描画する。
/// </summary>
class TankVisual : public IRenderer
{
public:
	/// <summary>
	/// 初期状態を設定する。
	/// </summary>
	void Init(bool enemyColor = false);
	/// <summary>
	/// 発射した砲身の反動を開始する。
	/// </summary>
	void OnShotFired(const Vector3& muzzlePosition, const Vector3& direction, float bulletSizeMultiplier = 1.0f);

	/// <summary>
	/// 毎フレームの処理を更新する。
	/// </summary>
	void Update(const Vector3& position, const Vector3& aimDirection);
	void UpdatePeripheralTurrets(const Vector3& position, const Vector3& forward,
	                 const std::array<Vector3, 5>* directions = nullptr);
	void UpdateAutoTurret(const Vector3& position, const Vector3& direction);

	/// <summary>
	/// 画面へ描画する。
	/// </summary>
	void Render(RenderContext& rc, float opacity);
	void OnTlanslucentRender(RenderContext& rc) override;

	/// <summary>
	/// レベルに応じた拡大率を設定する。
	/// </summary>
	void SetLevelScale(float scale);

	/// <summary>
	/// 戦車の種類を設定する。
	/// </summary>
	void SetTankClass(PlayerEvolution::TankClass tankClass)
	{
		if (m_tankClass != tankClass)
		{
			m_tankClass = tankClass;
			ResetRecoil();
		}
	}

private:
	void UpdateLandmineShell(const Vector3& modelPosition, const Vector3& shellScale, const Quaternion& shellRotation, float deltaTime);
	void UpdateSquareTankSpawners(const Vector3& modelPosition, const Vector3& direction, bool factory);
	void UpdateBattleshipSpawners(const Vector3& modelPosition, const Vector3& direction);
	void UpdateGunnerBarrels(const Vector3& modelPosition, const Vector3& direction, const Vector3& right);
	void UpdateDestroyerBarrel(const Vector3& modelPosition, const Vector3& direction);
	void UpdateHybridSpawner(const Vector3& modelPosition, const Vector3& direction);
	void UpdateAnnihilator(const Vector3& modelPosition, const Quaternion& bodyRotation, const Quaternion& forwardRotation, const Vector3& bodyScale, const Vector3& normalBarrelScale);
	// 共通
	/// <summary>
	/// 照準方向から砲身の回転を作る。
	/// </summary>
	Quaternion CreateBarrelRotation(const Vector3& direction, bool allowPitch = false);

	/// <summary>
	/// 基本戦車の砲身の位置と回転を更新する。
	/// </summary>
	void UpdateBasic();

	/// <summary>
	/// 基本戦車を描画する。
	/// </summary>
	void RenderBasic(RenderContext& rc);

	/// <summary>
	/// Twinの砲身の位置と回転を更新する。
	/// </summary>
	void UpdateTwin(const Vector3& modelPosition, const Vector3& right);

	/// <summary>
	/// Twinを描画する。
	/// </summary>
	void RenderTwin(RenderContext& rc);

	/// <summary>
	/// Triple Shotの砲身の位置と回転を更新する。
	/// </summary>
	void UpdateTripleShot(const Vector3& direction);

	/// <summary>
	/// Triple Shotを描画する。
	/// </summary>
	void RenderTripleShot(RenderContext& rc);

	/// <summary>
	/// Quad Tankの砲身の位置と回転を更新する。
	/// </summary>
	void UpdateQuadTank(const Vector3& direction);

	/// <summary>
	/// Quad Tankを描画する。
	/// </summary>
	void RenderQuadTank(RenderContext& rc);

	/// <summary>
	/// Twin Flankの砲身の位置と回転を更新する。
	/// </summary>
	void UpdateTwinFlank(const Vector3& modelPosition, const Vector3& direction, const Vector3& right);

	/// <summary>
	/// Twin Flankを描画する。
	/// </summary>
	void RenderTwinFlank(RenderContext& rc);

	/// <summary>
	/// Sniperの砲身の位置と回転を更新する。
	/// </summary>
	void UpdateSniper();

	/// <summary>
	/// Sniperを描画する。
	/// </summary>
	void RenderSniper(RenderContext& rc);

	/// <summary>
	/// Assassinの砲身の位置と回転を更新する。
	/// </summary>
	void UpdateAssassin();
	void UpdateHunterEvolution(const Vector3& position, const Vector3& direction);
	void RenderHunterEvolution(RenderContext& rc);
	void UpdateStalker(const Vector3& position, const Quaternion& bodyRotation, const Vector3& direction);
	void RenderStalkerFade(float opacity);
	/// <summary>Rangerの長砲身と台形の根元を配置する。</summary>
	void UpdateRanger(const Vector3& modelPosition, const Vector3& direction);
	/// <summary>Rangerの砲身と根元を描画する。</summary>
	void RenderRanger(RenderContext& rc);

	/// <summary>
	/// Assassinを描画する。
	/// </summary>
	void RenderAssassin(RenderContext& rc);

	/// <summary>
	/// Hunterの砲身の位置と回転を更新する。
	/// </summary>
	void UpdateHunter(const Vector3& modelPosition, const Vector3& right);

	/// <summary>
	/// Hunterを描画する。
	/// </summary>
	void RenderHunter(RenderContext& rc);

	/// <summary>
	/// Trapperの砲身の位置と回転を更新する。
	/// </summary>
	void UpdateTrapper(const Vector3& modelPosition, const Vector3& direction);

	/// <summary>
	/// Trapperを描画する。
	/// </summary>
	void RenderTrapper(RenderContext& rc);

	/// <summary>
	/// Machine Gunの砲身の位置と回転を更新する。
	/// </summary>
	void UpdateMachineGun();

	/// <summary>
	/// Machine Gunを描画する。
	/// </summary>
	void RenderMachineGun(RenderContext& rc);

	/// <summary>
	/// Flank Guardの砲身の位置と回転を更新する。
	/// </summary>
	void UpdateFlankGuard(const Vector3& direction);
	void UpdateRocketeer(const Vector3& modelPosition, const Quaternion& forwardRotation, const Vector3& barrelScale);
	void UpdateSkimmer();
	void UpdateRearPropulsion(const Vector3& direction);

	/// <summary>
	/// Flank Guardを描画する。
	/// </summary>
	void RenderFlankGuard(RenderContext& rc);

	/// <summary>
	/// Smasherの砲身の位置と回転を更新する。
	/// </summary>
	void UpdateSmasher(const Vector3& modelPosition);

	/// <summary>
	/// Smasherを描画する。
	/// </summary>
	void RenderSmasher(RenderContext& rc);

	/// <summary>
	/// Sprayerの砲身の位置と回転を更新する。
	/// </summary>
	void UpdateSprayer(const Vector3& direction);

	/// <summary>
	/// Sprayerを描画する。
	/// </summary>
	void RenderSprayer(RenderContext& rc);

private:
	// 反動は描画用の砲身だけに適用し、当たり判定と発射位置は変えない。
	class RecoilBarrelRender : public ModelRender
	{
	public:
		/// <summary>
		/// 座標を設定する。
		/// </summary>
		void SetPosition(const Vector3& position);
		/// <summary>
		/// 回転を設定する。
		/// </summary>
		void SetRotation(const Quaternion& rotation);
		/// <summary>
		/// 砲身に発射時の反動を加える。
		/// </summary>
		void Kick(float distance);
		void SetRecoilDirection(const Vector3& direction);
		Vector3 GetVisualPosition() const;
		/// <summary>
		/// 砲身の反動を時間経過に合わせて進める。
		/// </summary>
		void AdvanceRecoil(float deltaTime);
		/// <summary>
		/// 砲身の反動を初期状態に戻す。
		/// </summary>
		void ResetRecoil();

		/// <summary>
		/// 反動を加える前の砲身の座標を取得する。
		/// </summary>
		const Vector3& GetRestPosition() const
		{
			return m_restPosition;
		}

		/// <summary>
		/// 前方方向を取得する。
		/// </summary>
		const Vector3& GetForward() const
		{
			return m_forward;
		}

	private:
		/// <summary>
		/// 発射方向と反対向きの反動を加える。
		/// </summary>
		void ApplyRecoil();
		Vector3 m_restPosition = Vector3::Zero;
		Vector3 m_forward = Vector3(0.0f, 0.0f, -1.0f);
		float m_recoilTime = 0.0f;
		float m_recoilDistance = 0.0f;
	};

	/// <summary>
	/// 反動を管理する砲身の一覧を取得する。
	/// </summary>
	std::array<RecoilBarrelRender*, 22> GetBarrels();
	std::array<RecoilBarrelRender*, 5> GetCoaxialBarrels();
	/// <summary>Twin系最終進化の砲身配置を更新する。</summary>
	void UpdateTwinEvolution(const Vector3& position, const Vector3& direction);
	/// <summary>Twin系最終進化を描画する。</summary>
	void RenderTwinEvolution(RenderContext& rc);
	std::array<RecoilBarrelRender, 11> m_twinEvolutionBarrels;
	/// <summary>
	/// 砲身の反動を初期状態に戻す。
	/// </summary>
	void ResetRecoil();

	// Body
	ModelRender m_bodyRender;
	bool m_enemyColor = false;
	ModelRender m_annihilatorBody;
	RecoilBarrelRender m_annihilatorBarrel;
	RecoilBarrelRender m_rocketeerBarrel;
	Model m_stalkerFadeBody;
	Model m_stalkerFadeBarrel;
	Vector4 m_stalkerFadeParameters = Vector4(1, 0, 0, 0);
	Vector3 m_stalkerBodyPosition = Vector3::Zero;
	Quaternion m_stalkerBodyRotation = Quaternion::Identity;
	Vector3 m_managerSpawnerPosition = Vector3::Zero;
	Vector3 m_managerSpawnerScale = Vector3::One;
	Quaternion m_stalkerBarrelRotation = Quaternion::Identity;

	// 通常砲身
	RecoilBarrelRender m_barrelRender1;

	RecoilBarrelRender m_barrelRender2;

	RecoilBarrelRender m_barrelRender3;

	RecoilBarrelRender m_barrelRender4;

	RecoilBarrelRender m_barrelRender5;

	// Machine Gun
	RecoilBarrelRender m_machineGunBarrelRender;

	// Trapper
	RecoilBarrelRender m_trapperBarrelRender;
	RecoilBarrelRender m_triTrapperSideBarrels[2];
	ModelRender m_necromancerBody;
	ModelRender m_necromancerSides[2];
	ModelRender m_droneSpawners[4];
	ModelRender m_battleshipSpawners[4];
	void RenderAutoTurret(RenderContext& rc);
	std::array<ModelRender, 5> m_peripheralTurretBases;
	ModelRender m_autoTurretBase;
	ModelRender m_autoTurretBarrel;

	// Smasher
	ModelRender m_smasherShellRender;
	ModelRender m_spikeShellRender;
	ModelRender m_landmineLowerShell;
	std::array<Model, 2> m_landmineFadeShells;
	std::array<Quaternion, 2> m_landmineShellRotations;

	float m_smasherRotationDeg = 0.0f;
	float m_landmineLowerRotationDeg = 30.0f;

	// Level Scale
	float m_levelScale = 1.0f;

	// Tank Class
	PlayerEvolution::TankClass m_tankClass = PlayerEvolution::Basic;
};
