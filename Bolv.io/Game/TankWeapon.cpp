#include "stdafx.h"
#include "TankWeapon.h"
#include "TrapperSettings.h"
#include "ControllerInput.h"
#include "TwinEvolution.h"
#include "HunterEvolution.h"
#include "GunnerSettings.h"
#include "TankStatsFormula.h"
#include "Bullet.h"
#include "system/system.h"
#include "Player.h"
#include "PlayerUpgradeUI.h"
#include "PlayerEvolutionUI.h"
#include "AudioManager.h"

#include <cmath>
#include <cstdlib>

namespace
{
	const float PI = 3.14159265f;

	bool UsesAssassinWeapon(PlayerEvolution::TankClass tankClass)
	{
		return tankClass == PlayerEvolution::Assassin || tankClass == PlayerEvolution::Ranger ||
		       tankClass == PlayerEvolution::Stalker;
	}

	// Hunter Reload
	// Reload Lv:
	// 0  1  2  3  4  5  6  7
	// Tick:
	// 38 35 32 29 27 24 22 20
	// 1tick = 0.04秒
	const int HUNTER_RELOAD_TICKS[8] = {38, 35, 32, 29, 27, 24, 22, 20};

	const float DIEP_TICK_SECONDS = 0.04f;
} // namespace

// Update
void TankWeapon::Update(const Vector3& playerPosition, const Vector3& aimDirection)
{
	// 別アプリ操作中は撃たない
	if (GetForegroundWindow() != g_hWnd)
	{
		m_remainingTime = std::fmax(0.0f, m_remainingTime);
		m_triAngleHoldTime = 0.0f;
		m_hunterSecondShotPending = false;

		m_hunterSecondShotRemainingTime = 0.0f;

		return;
	}

	const bool autoFireKeyHeld = (GetAsyncKeyState('E') & 0x8000) != 0;
	const bool autoFirePressed = autoFireKeyHeld && !m_autoFireKeyHeld;
	m_autoFireKeyHeld = autoFireKeyHeld;

	const float deltaTime = g_gameTime->GetFrameDeltaTime();
	m_sprayerPattern.Advance(deltaTime);
	if (m_gunnerTrapRemaining > 0)
		m_gunnerTrapRemaining -= deltaTime;

	// リロード
	// 冷却中だけ時間を進め、発射可能になったフレームの超過分を残す。
	// 初回射撃や待機中の時間は、次の連射を早めるために使わない。
	if (m_remainingTime > 0.0f)
	{
		m_remainingTime -= deltaTime;
	}

	if (m_waitForFireRelease)
	{
		m_remainingTime = std::fmax(0.0f, m_remainingTime);
		if ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) == 0 && !ControllerInput::FireHeld())
		{
			m_waitForFireRelease = false;
		}
		return;
	}

	Player* player = FindGO<Player>("player");
	const auto tankClass = player ? player->GetEvolution().GetCurrentClass() : PlayerEvolution::Basic;
	if (tankClass == PlayerEvolution::AutoSmasher || tankClass == PlayerEvolution::AutoTrapper ||
	    tankClass == PlayerEvolution::AutoGunner)
		UpdateAutoTurret(*player, playerPosition, aimDirection, deltaTime);
	else if (tankClass == PlayerEvolution::Overtrapper || tankClass == PlayerEvolution::Hybrid)
		UpdateDrones(*player, playerPosition, aimDirection, deltaTime);

	// 進化カード・保留ボタンの表示位置と共通の判定を使う。
	const bool evolutionPointer = !ControllerInput::IsCurrent() && PlayerEvolutionUI::PointerBlocksShooting();
	const int turretCount = PlayerEvolution::GetPeripheralTurretCount(tankClass);
	if (evolutionPointer && turretCount == 0)
	{
		m_remainingTime = std::fmax(0.0f, m_remainingTime);
		m_hunterSecondShotPending = false;

		m_hunterSecondShotRemainingTime = 0.0f;

		return;
	}

	const bool controller = ControllerInput::IsCurrent();
	const bool cursorMode = !controller && (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
	if (autoFirePressed && !controller && !cursorMode)
		m_autoFire = !m_autoFire;
	const bool fireHeld = controller
	    ? ControllerInput::FireHeld() && !PlayerEvolutionUI::ControllerHasFocus() && !ControllerInput::Pressed(XINPUT_GAMEPAD_Y)
	    : !cursorMode && !PlayerUpgradeUI::PointerBlocksShooting() &&
	          (m_autoFire || (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0);

	if (turretCount > 0)
	{
		const bool rearAim = tankClass == PlayerEvolution::Auto5 && !controller && !cursorMode &&
		                     !evolutionPointer && !PlayerUpgradeUI::PointerBlocksShooting() &&
		                     (GetAsyncKeyState(VK_MBUTTON) & 0x8000) != 0;
		UpdatePeripheralTurrets(*player, playerPosition, rearAim ? aimDirection * -1.0f : aimDirection,
		                        deltaTime, (fireHeld && !evolutionPointer) || rearAim, turretCount);
		return;
	}

	if (PlayerEvolution::UsesManualDrones(tankClass))
	{
		const bool repel = controller
		    ? ControllerInput::LeftTriggerHeld() && !PlayerEvolutionUI::ControllerHasFocus()
		    : !cursorMode && (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
		UpdateDrones(*player, playerPosition, aimDirection, deltaTime, fireHeld, repel);
		return;
	}

	if (PlayerEvolution::UsesRearPropulsion(tankClass))
	{
		constexpr float rearHoldDelay = 0.12f;
		constexpr float rearBulletSize = 0.85f;
		if (m_triAngleRearReload > 0.0f)
			m_triAngleRearReload -= deltaTime;
		if (m_fighterSideReload > 0.0f)
			m_fighterSideReload -= deltaTime;

		if (!fireHeld || aimDirection.x * aimDirection.x + aimDirection.z * aimDirection.z <= 0.0001f)
		{
			m_triAngleHoldTime = 0.0f;
			m_remainingTime = std::fmax(0.0f, m_remainingTime);
			m_triAngleRearReload = std::fmax(0.0f, m_triAngleRearReload);
			m_fighterSideReload = std::fmax(0.0f, m_fighterSideReload);
			return;
		}

		const float interval = player->GetStats().GetReloadInterval();
		if (m_remainingTime <= 0.0f)
		{
			Fire(playerPosition, aimDirection, 0.0f, 0.0f, 1.0f, TankStatsFormula::TRI_ANGLE_FRONT_LENGTH, 1.0f, 0.25f);
			m_remainingTime = m_remainingTime > -interval ? interval + m_remainingTime : interval;
		}

		m_triAngleHoldTime = std::fmin(rearHoldDelay, m_triAngleHoldTime + deltaTime);
		if (m_triAngleHoldTime < rearHoldDelay)
		{
			m_triAngleRearReload = std::fmax(0.0f, m_triAngleRearReload);
			m_fighterSideReload = std::fmax(0.0f, m_fighterSideReload);
			return;
		}
		if (m_triAngleRearReload <= 0.0f)
		{
			for (const float side : {-1.0f, 1.0f})
			{
				Fire(playerPosition, aimDirection, 0.0f, side * TankStatsFormula::TRI_ANGLE_REAR_ANGLE,
				     rearBulletSize, TankStatsFormula::TRI_ANGLE_REAR_LENGTH, 0.20f, 2.4f);
				if (tankClass == PlayerEvolution::Booster)
					Fire(playerPosition, aimDirection, 0.0f, side * TankStatsFormula::BOOSTER_OUTER_REAR_ANGLE,
					     rearBulletSize, TankStatsFormula::BOOSTER_OUTER_REAR_LENGTH, 0.20f, 1.8f);
			}
			m_triAngleRearReload = m_triAngleRearReload > -interval ? interval + m_triAngleRearReload : interval;
		}
		if (tankClass == PlayerEvolution::Fighter && m_fighterSideReload <= 0.0f)
		{
			const float sideInterval = interval * (100.0f / 66.0f);
			for (const float side : {-1.0f, 1.0f})
				Fire(playerPosition, aimDirection, 0.0f, side * TankStatsFormula::FIGHTER_SIDE_ANGLE,
				     0.95f, TankStatsFormula::FIGHTER_SIDE_LENGTH, 0.80f, 0.25f);
			m_fighterSideReload = m_fighterSideReload > -sideInterval ? sideInterval + m_fighterSideReload : sideInterval;
		}
		return;
	}

	// Hunter 2発目
	// 小さい弾のあと、
	// 少し遅れて大きい弾を撃つ。
	// 左クリックを離したら
	// 2発目をキャンセル。
	if (m_hunterSecondShotPending)
	{
		if (!fireHeld)
		{
			m_hunterSecondShotPending = false;

			m_hunterSecondShotRemainingTime = 0.0f;
		}
		else
		{
			m_hunterSecondShotRemainingTime -= deltaTime;

			if (m_hunterSecondShotRemainingTime <= 0.0f)
			{
				FireHunterSecondShot(playerPosition, aimDirection);

				m_hunterSecondShotPending = false;

				m_hunterSecondShotRemainingTime = 0.0f;
			}
		}
	}

	if (!fireHeld)
	{
		m_gunnerTrapRemaining = std::fmax(0.0f, m_gunnerTrapRemaining);
		m_remainingTime = std::fmax(0.0f, m_remainingTime);
		return;
	}

	// 照準方向確認
	const float lengthSquared =
	    aimDirection.x * aimDirection.x + aimDirection.y * aimDirection.y + aimDirection.z * aimDirection.z;

	if (lengthSquared <= 0.0001f)
	{
		m_remainingTime = std::fmax(0.0f, m_remainingTime);
		return;
	}

	// Sprayerは大小の砲身に独立した発射間隔を持つ。
	if (tankClass == PlayerEvolution::Sprayer)
	{
		const int reloadLevel = player->GetStats().GetLevel(PlayerStats::Reload);
		FireSprayer(playerPosition, aimDirection, reloadLevel);
		return;
	}
	m_sprayerPattern.Reset();

	// 後方ランチャーは前方の小砲身と別周期で発射する。
	if (tankClass == PlayerEvolution::GunnerTrapper && m_gunnerTrapRemaining <= 0.0f)
	{
		FireTrapper(playerPosition, aimDirection * -1.0f, true);
		const int reload = player->GetStats().GetLevel(PlayerStats::Reload);
		const float interval = GunnerSettings::REAR_RELOAD_TICKS[reload] * DIEP_TICK_SECONDS;
		m_gunnerTrapRemaining = m_gunnerTrapRemaining > -interval ? m_gunnerTrapRemaining + interval : interval;
	}

	// それ以外の戦車は従来の共通リロードを使う。
	if (m_remainingTime > 0.0f)
	{
		return;
	}

	if (const auto* pattern = HunterEvolution::Find(tankClass))
	{
		const int step = m_hunterEvolutionStep % pattern->count;
		const auto& barrel = pattern->barrels[step];
		Fire(playerPosition, aimDirection, 0, 0, barrel.bulletSize, barrel.length);
		m_hunterEvolutionStep = (step + 1) % pattern->count;
		const int reloadLevel = player->GetStats().GetLevel(PlayerStats::Reload);
		const float interval = HunterEvolution::ShotInterval(tankClass, m_hunterEvolutionStep, reloadLevel,
		                                                   player->GetReloadInterval());
		m_remainingTime = m_remainingTime > -interval ? m_remainingTime + interval : interval;
		return;
	}
	m_hunterEvolutionStep = 0;

	// Smasher
	if (PlayerEvolution::IsSmasherFamily(tankClass))
	{
		m_remainingTime = std::fmax(0.0f, m_remainingTime);
		m_twinFireLeft = true;

		return;
	}

	if (tankClass == PlayerEvolution::Gunner || tankClass == PlayerEvolution::AutoGunner ||
	    tankClass == PlayerEvolution::GunnerTrapper)
	{
		const bool trapper = tankClass == PlayerEvolution::GunnerTrapper;
		const int count = trapper ? GunnerSettings::TRAPPER_BARREL_COUNT : GunnerSettings::BARREL_COUNT;
		const int step = m_gunnerStep % count;
		const auto& barrel = trapper ? GunnerSettings::TRAPPER_BARRELS[step] : GunnerSettings::BARRELS[step];
		const float random01 = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
		const float spread = (2.0f * random01 - 1.0f) * GunnerSettings::SPREAD_DEGREES;
		Fire(playerPosition, aimDirection, barrel.offset, spread,
		     trapper ? GunnerSettings::TRAPPER_BULLET_SIZE : GunnerSettings::BULLET_SIZE, barrel.length);
		m_gunnerStep = (step + 1) % count;
	}
	// 最終進化は共通の配置から弾を生成する。
	else if (TwinEvolution::Find(tankClass) != nullptr)
	{
		FireTwinEvolution(playerPosition, aimDirection, tankClass);
	}
	else if (tankClass == PlayerEvolution::Basic)
	{
		FireBasic(playerPosition, aimDirection);
	}

	// Twin
	else if (tankClass == PlayerEvolution::Twin)
	{
		FireTwin(playerPosition, aimDirection);
	}

	// Triple Shot
	else if (tankClass == PlayerEvolution::TripleShot)
	{
		FireTripleShot(playerPosition, aimDirection);
	}

	// Quad Tank
	else if (tankClass == PlayerEvolution::QuadTank)
	{
		FireQuadTank(playerPosition, aimDirection);
	}

	// Twin Flank
	else if (tankClass == PlayerEvolution::TwinFlank)
	{
		FireTwinFlank(playerPosition, aimDirection);
	}

	// Sniper
	else if (tankClass == PlayerEvolution::Sniper)
	{
		FireSniper(playerPosition, aimDirection);
	}

	// Assassin
	else if (UsesAssassinWeapon(tankClass))
	{
		FireAssassin(playerPosition, aimDirection);
	}

	// Hunter
	else if (tankClass == PlayerEvolution::Hunter)
	{
		FireHunter(playerPosition, aimDirection);
	}

	// Trapper
	else if (tankClass == PlayerEvolution::Trapper || tankClass == PlayerEvolution::MegaTrapper ||
	         tankClass == PlayerEvolution::TriTrapper || tankClass == PlayerEvolution::AutoTrapper ||
	         tankClass == PlayerEvolution::Overtrapper)
	{
		FireTrapper(playerPosition, aimDirection);
	}

	// Machine Gun
	else if (tankClass == PlayerEvolution::MachineGun)
	{
		FireMachineGun(playerPosition, aimDirection);
	}

	// Destroyerは大型弾を正面へ1発だけ発射する。
	else if (tankClass == PlayerEvolution::Skimmer)
	{
		Fire(playerPosition, aimDirection, 0.0f, 0.0f, TankStatsFormula::SKIMMER_BULLET_SCALE,
		     TankStatsFormula::SKIMMER_INNER_LENGTH);
	}
	else if (tankClass == PlayerEvolution::Rocketeer)
	{
		Fire(playerPosition, aimDirection, 0.0f, 0.0f, TankStatsFormula::ROCKETEER_BULLET_SCALE);
	}
	else if (tankClass == PlayerEvolution::Destroyer || tankClass == PlayerEvolution::Hybrid)
	{
		Fire(playerPosition, aimDirection, 0.0f, 0.0f, TankStatsFormula::DESTROYER_BULLET_SIZE);
	}
	else if (tankClass == PlayerEvolution::Annihilator)
	{
		Fire(playerPosition, aimDirection, 0.0f, 0.0f, TankStatsFormula::ANNIHILATOR_BULLET_SIZE);
	}

	// Flank Guard
	else if (tankClass == PlayerEvolution::FlankGuard)
	{
		FireFlankGuard(playerPosition, aimDirection);
	}

	// その他
	else
	{
		FireBasic(playerPosition, aimDirection);
	}

	// 次の発射までの時間
	if (player != nullptr)
	{
		float reloadInterval = player->GetReloadInterval();

		if (TwinEvolution::Find(tankClass) != nullptr)
		{
			reloadInterval =
			    TwinEvolution::GetReloadInterval(tankClass, player->GetStats().GetLevel(PlayerStats::Reload));
		}
		else if (tankClass == PlayerEvolution::Twin)
		{
			reloadInterval *= GetTwinReloadMultiplier();
		}

		// Triple Shot
		else if (tankClass == PlayerEvolution::TripleShot)
		{
			reloadInterval *= GetTripleShotReloadMultiplier();
		}

		// Twin Flank
		else if (tankClass == PlayerEvolution::TwinFlank)
		{
			reloadInterval *= GetTwinFlankReloadMultiplier();
		}

		// Machine Gun
		else if (tankClass == PlayerEvolution::GunnerTrapper)
		{
			reloadInterval /= GunnerSettings::TRAPPER_BARREL_COUNT;
		}
		else if (tankClass == PlayerEvolution::Gunner || tankClass == PlayerEvolution::AutoGunner)
		{
			// 各砲身がBasicと同じ周期で、4本をずらして撃つ。
			reloadInterval /= GunnerSettings::BARREL_COUNT;
		}
		else if (tankClass == PlayerEvolution::MachineGun)
		{
			reloadInterval =
			    TankStatsFormula::GetMachineGunReloadInterval(player->GetStats().GetLevel(PlayerStats::Reload));
		}

		else if (tankClass == PlayerEvolution::Skimmer || tankClass == PlayerEvolution::Rocketeer)
		{
			reloadInterval = TankStatsFormula::GetDestroyerReloadInterval(player->GetStats().GetLevel(PlayerStats::Reload))
			                 * (25.0f / 26.0f);
		}
		else if (tankClass == PlayerEvolution::Destroyer || tankClass == PlayerEvolution::Hybrid ||
		         tankClass == PlayerEvolution::Annihilator)
		{
			reloadInterval =
			    TankStatsFormula::GetDestroyerReloadInterval(player->GetStats().GetLevel(PlayerStats::Reload));
		}

		// Sniper
		else if (tankClass == PlayerEvolution::Sniper)
		{
			reloadInterval =
			    TankStatsFormula::GetSniperReloadInterval(player->GetStats().GetLevel(PlayerStats::Reload));
		}

		// Assassin
		else if (UsesAssassinWeapon(tankClass))
		{
			reloadInterval =
			    TankStatsFormula::GetAssassinReloadInterval(player->GetStats().GetLevel(PlayerStats::Reload));
		}

		// Hunter
		// Reload Lv0～7
		// 38,35,32,29,27,24,22,20 tick
		else if (tankClass == PlayerEvolution::Hunter)
		{
			int reloadLevel = player->GetStats().GetLevel(PlayerStats::Reload);

			if (reloadLevel < 0)
			{
				reloadLevel = 0;
			}

			if (reloadLevel > 7)
			{
				reloadLevel = 7;
			}

			reloadInterval = static_cast<float>(HUNTER_RELOAD_TICKS[reloadLevel]) * DIEP_TICK_SECONDS;
		}

		// Trapper
		// Reload Lv0～7
		// 23,21,19,18,16,15,14,12 tick
		else if (tankClass == PlayerEvolution::Trapper || tankClass == PlayerEvolution::MegaTrapper ||
		         tankClass == PlayerEvolution::TriTrapper || tankClass == PlayerEvolution::AutoTrapper ||
		         tankClass == PlayerEvolution::Overtrapper)
		{
			int reloadLevel = player->GetStats().GetLevel(PlayerStats::Reload);

			reloadInterval = GetTrapperReloadInterval(reloadLevel, tankClass == PlayerEvolution::MegaTrapper);
			if (tankClass == PlayerEvolution::TriTrapper)
				reloadInterval /= TrapperSettings::TRI_LAUNCHER_COUNT;
		}

		// 通常のフレーム超過は引き継ぐ。1周期以上遅れた場合は借りを残さず、
		// 復帰後のフレームで弾が立て続けに生成されるのを防ぐ。
		m_remainingTime = (m_remainingTime > -reloadInterval) ? m_remainingTime + reloadInterval : reloadInterval;
	}
	else
	{
		m_remainingTime = m_fireInterval;
	}
}

// Fire
void TankWeapon::Fire(const Vector3& playerPosition, const Vector3& aimDirection, float sideOffset,
                      float angleOffsetDeg, float bulletSizeMultiplier, float muzzleDistanceMultiplier,
                      float shotDamageMultiplier, float shotRecoilMultiplier)
{
	// 基準射撃方向
	Vector3 direction = aimDirection;

	direction.y = 0.0f;

	const float directionLengthSquared = direction.x * direction.x + direction.z * direction.z;

	if (directionLengthSquared <= 0.0001f)
	{
		return;
	}

	direction.Normalize();

	// 角度オフセット
	if (angleOffsetDeg != 0.0f)
	{
		const float angleRad = angleOffsetDeg * PI / 180.0f;

		const float cosValue = std::cos(angleRad);

		const float sinValue = std::sin(angleRad);

		const float originalX = direction.x;

		const float originalZ = direction.z;

		direction.x = originalX * cosValue + originalZ * sinValue;

		direction.z = -originalX * sinValue + originalZ * cosValue;

		direction.Normalize();
	}

	// Player取得
	Player* player = FindGO<Player>("player");

	// 弾性能
	float damage = 1;

	float speed = 500.0f;

	float penetration = 100;

	float collisionDamage = 100;

	float levelScale = 1.0f;

	PlayerEvolution::TankClass tankClass = PlayerEvolution::Basic;

	if (player != nullptr)
	{
		tankClass = player->GetEvolution().GetCurrentClass();

		damage = player->GetBulletDamage();

		speed = player->GetBulletSpeed();

		penetration = player->GetBulletPenetration();

		collisionDamage = player->GetBulletCollisionDamage();

		// 基本値に砲身ごとの倍率を掛ける。HPへ反映するまで丸めず、
		// Twinの4.55など、一発に含まれる小数も保持する。
		float damageMultiplier = 1.0f;
		float penetrationMultiplier = 1.0f;
		if (const auto* pattern = TwinEvolution::Find(tankClass))
		{
			damageMultiplier = pattern->damage;
			penetrationMultiplier = pattern->penetration;
		}
		else if (tankClass == PlayerEvolution::Twin)
		{
			damageMultiplier = 0.585f;
			penetrationMultiplier = 0.9f;
		}
		else if (tankClass == PlayerEvolution::TripleShot)
		{
			damageMultiplier = 0.7f;
		}
		else if (tankClass == PlayerEvolution::MachineGun)
		{
			damageMultiplier = TankStatsFormula::GetMachineGunBulletDamageMultiplier();
		}
		else if (tankClass == PlayerEvolution::GunnerTrapper)
		{
			// 前方弾はガンナーと同じ威力で、弾速・貫通はBasicと同じ。
			damageMultiplier = GunnerSettings::BULLET_DAMAGE_MULTIPLIER;
		}
		else if (tankClass == PlayerEvolution::Gunner || tankClass == PlayerEvolution::AutoGunner)
		{
			damageMultiplier = tankClass == PlayerEvolution::AutoGunner ? GunnerSettings::AUTO_GUNNER_MAIN_DAMAGE_MULTIPLIER
			                                                           : GunnerSettings::BULLET_DAMAGE_MULTIPLIER;
			penetrationMultiplier = GunnerSettings::BULLET_PENETRATION_MULTIPLIER;
			speed *= GunnerSettings::BULLET_SPEED_MULTIPLIER;
		}
		else if (tankClass == PlayerEvolution::Skimmer)
		{
			// 現行Destroyerの主砲威力の半分。
			damageMultiplier = 1.5f;
			penetrationMultiplier = 2.0f;
			speed *= 0.7f;
		}
		else if (tankClass == PlayerEvolution::Rocketeer)
		{
			damageMultiplier = 2.5f;
			penetrationMultiplier = 2.2f;
			speed *= 0.62f;
		}
		else if (tankClass == PlayerEvolution::Destroyer || tankClass == PlayerEvolution::Hybrid ||
		         tankClass == PlayerEvolution::Annihilator)
		{
			// Basic基準で威力3倍、弾の耐久2倍。
			damageMultiplier = 3.0f;
			penetrationMultiplier = 2.0f;
			speed *= tankClass == PlayerEvolution::Annihilator ? TankStatsFormula::ANNIHILATOR_BULLET_SPEED_MULTIPLIER : 0.7f;
		}
		else if (tankClass == PlayerEvolution::QuadTank)
		{
			damageMultiplier = 0.75f;
		}
		else if (tankClass == PlayerEvolution::TwinFlank)
		{
			damageMultiplier = GetTwinFlankBulletDamageMultiplier();
			penetrationMultiplier = GetTwinFlankBulletPenetrationMultiplier();
		}
		else if (const auto* pattern = HunterEvolution::Find(tankClass))
		{
			damageMultiplier = pattern->damage;
			speed *= pattern->speed;
		}
		else if (tankClass == PlayerEvolution::Hunter)
		{
			damageMultiplier = GetHunterBulletDamageMultiplier();
		}
		damage *= damageMultiplier;
		collisionDamage *= damageMultiplier;
		penetration *= penetrationMultiplier;

		// Level Scale
		const int currentLevel = player->GetProgress().GetLevel();

		levelScale = TankStatsFormula::GetLevelScale(currentLevel);

		// Sniper
		if (tankClass == PlayerEvolution::Sniper)
		{
			speed *= GetSniperBulletSpeedMultiplier();
		}

		// Assassin
		else if (UsesAssassinWeapon(tankClass))
		{
			speed *= GetAssassinBulletSpeedMultiplier();
		}

		// Hunter
		else if (tankClass == PlayerEvolution::Hunter)
		{
			speed *= GetHunterBulletSpeedMultiplier();
		}
	}

	// 砲身ごとの威力補正。通常の戦車では倍率1のまま。
	damage *= shotDamageMultiplier;
	collisionDamage *= shotDamageMultiplier;

	// 発射位置
	Vector3 firePosition = playerPosition;

	firePosition.y += 30.0f * levelScale;

	// 右方向
	Vector3 right(direction.z, 0.0f, -direction.x);

	const float rightLengthSquared = right.x * right.x + right.z * right.z;

	if (rightLengthSquared > 0.0001f)
	{
		right.Normalize();
	}

	// 左右砲身位置
	firePosition += right * (sideOffset * levelScale);

	// 砲口まで前へ移動
	float muzzleDistance = 56.0f;

	if (tankClass == PlayerEvolution::Gunner || tankClass == PlayerEvolution::AutoGunner ||
	    tankClass == PlayerEvolution::GunnerTrapper ||
	    tankClass == PlayerEvolution::FlankGuard || tankClass == PlayerEvolution::Skimmer ||
	    PlayerEvolution::UsesRearPropulsion(tankClass) ||
	    TwinEvolution::Find(tankClass) != nullptr ||
	    HunterEvolution::Find(tankClass) != nullptr)
	{
		// 円柱砲身の先端に弾の半径を加える。
		muzzleDistance = 50.0f * muzzleDistanceMultiplier + 6.0f * bulletSizeMultiplier;
	}
	else if (tankClass == PlayerEvolution::Rocketeer)
	{
		muzzleDistance = TankStatsFormula::ROCKETEER_MUZZLE + 6.0f * bulletSizeMultiplier;
	}
	else if (tankClass == PlayerEvolution::Sniper)
	{
		muzzleDistance *= GetSniperMuzzleDistanceMultiplier();
	}

	// Assassin
	else if (UsesAssassinWeapon(tankClass))
	{
		muzzleDistance *= GetAssassinMuzzleDistanceMultiplier();
	}

	else if (tankClass == PlayerEvolution::MachineGun)
	{
		// Machine Gun本体の砲口から、弾の半径分だけ前に出す。
		muzzleDistance = 50.0f * SprayerShotPattern::MACHINE_GUN_BARREL_LENGTH + 6.0f;
	}

	else if (tankClass == PlayerEvolution::Destroyer || tankClass == PlayerEvolution::Hybrid ||
		         tankClass == PlayerEvolution::Annihilator)
	{
		// 共通の砲身先端に、機体ごとの弾の半径を足す。
		muzzleDistance = 50.0f + 6.0f * bulletSizeMultiplier;
	}

	// Hunter・Sprayerは、大小それぞれの砲身先端から発射する。
	else if (tankClass == PlayerEvolution::Hunter || tankClass == PlayerEvolution::Sprayer)
	{
		muzzleDistance *= muzzleDistanceMultiplier;
	}

	// 前方へ移動
	firePosition += direction * (muzzleDistance * levelScale);

	// 弾生成
	Bullet* bullet = NewGO<Bullet>(0, "bullet");

	if (bullet == nullptr)
	{
		return;
	}

	// Bulletサイズ
	// Hunterの小さい1発目などで使用。
	const float bulletScale = levelScale * bulletSizeMultiplier;

	// Init
	bullet->Init(firePosition, direction, damage, speed, penetration, collisionDamage, bulletScale);

	if (player && tankClass == PlayerEvolution::Skimmer)
	{
		const auto& stats = player->GetStats();
		const float interval = stats.GetReloadInterval() / TankStatsFormula::GetReloadInterval(0) / 3.0f;
		const bool reverse = ControllerInput::IsCurrent()
		    ? ControllerInput::Held(XINPUT_GAMEPAD_RIGHT_SHOULDER)
		    : (GetAsyncKeyState(VK_MBUTTON) & 0x8000) != 0;
		bullet->ConfigureSkimmerShell(stats.GetBulletDamageValue() * 0.18f, stats.GetBulletPenetrationValue(),
		                             stats.GetBulletSpeedValue() * 0.90f, interval, reverse);
	}
	else if (player && tankClass == PlayerEvolution::Rocketeer)
	{
		const auto& stats = player->GetStats();
		const float interval = 0.36f * stats.GetReloadInterval() / TankStatsFormula::GetReloadInterval(0);
		bullet->ConfigureRocket(stats.GetBulletDamageValue() * 0.18f, stats.GetBulletPenetrationValue(),
		                        stats.GetBulletSpeedValue() * 0.90f, interval);
	}

	if (player != nullptr)
	{
		player->NotifyShotFired(firePosition, direction, bulletSizeMultiplier, shotRecoilMultiplier);
	}

	// 弾の生成成功時に射撃SEを再生する。
	AudioManager* audioManager = FindGO<AudioManager>("audioManager");
	if (audioManager != nullptr)
	{
		audioManager->PlayShootSE();
	}
}
