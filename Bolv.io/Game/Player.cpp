#include "stdafx.h"
#include "ControllerInput.h"
#include "system/system.h"
#include "Player.h"
#include "PlayerEvolutionUI.h"
#include "DefenderBoss.h"
#include "TwinEvolution.h"

#include <cmath>

void Player::NotifyShotFired(const Vector3& muzzlePosition, const Vector3& direction, float bulletSizeMultiplier,
                             float shotRecoilMultiplier)
{
	m_cloakTime = 0;
	if (m_health.IsDead() || bulletSizeMultiplier <= 0.0f)
	{
		return;
	}

	m_tankVisual.OnShotFired(muzzlePosition, direction, bulletSizeMultiplier);
	m_muzzleSmoke.Emit(muzzlePosition, direction, GetLevelScale() * bulletSizeMultiplier);

	// Velocity impulse per successful shot, in Bolv.io world units / second.
	// Existing movement friction handles recovery; do not multiply by delta time.
	constexpr float BASE_SHOT_RECOIL = 30.0f;
	constexpr float DESTROYER_SHOT_RECOIL = 0.65f * 15.0f;
	bool scaleRecoilByBulletArea = true;
	float recoilMultiplier = 1.0f;
	switch (m_evolution.GetCurrentClass())
	{
	case PlayerEvolution::AutoSmasher:
		recoilMultiplier = 0.18f;
		break;
	case PlayerEvolution::Landmine:
	case PlayerEvolution::Spike:
	case PlayerEvolution::Smasher:
		return;
	case PlayerEvolution::Twin:
		recoilMultiplier = 0.25f;
		break;
	case PlayerEvolution::TwinFlank:
	case PlayerEvolution::QuadTank:
		recoilMultiplier = 0.5f;
		break;
	case PlayerEvolution::TripleShot:
		recoilMultiplier = 0.4f;
		break;
	case PlayerEvolution::AutoGunner:
	case PlayerEvolution::Gunner:
		recoilMultiplier = 0.45f;
		break;
	case PlayerEvolution::MachineGun:
	case PlayerEvolution::Sprayer:
		recoilMultiplier = 0.65f;
		break;
	case PlayerEvolution::Rocketeer:
	case PlayerEvolution::Skimmer:
		scaleRecoilByBulletArea = false;
		recoilMultiplier = 0.10f;
		break;
	case PlayerEvolution::Hybrid:
	case PlayerEvolution::Destroyer:
		// Wiki記載のMachine Gunに対する1発の反動15倍を適用する。
		recoilMultiplier = DESTROYER_SHOT_RECOIL;
		scaleRecoilByBulletArea = false;
		break;
	case PlayerEvolution::Annihilator:
		recoilMultiplier = DESTROYER_SHOT_RECOIL * TankStatsFormula::ANNIHILATOR_RECOIL_MULTIPLIER;
		scaleRecoilByBulletArea = false;
		break;
	case PlayerEvolution::Sniper:
	case PlayerEvolution::Assassin:
	case PlayerEvolution::Ranger:
	case PlayerEvolution::Stalker:
		recoilMultiplier = 1.25f;
		break;
	case PlayerEvolution::Trapper:
		recoilMultiplier = 0.8f;
		break;
	default:
		break;
	}

	if (const auto* pattern = TwinEvolution::Find(m_evolution.GetCurrentClass()))
	{
		recoilMultiplier = pattern->recoil;
	}

	const float sizeRecoil = scaleRecoilByBulletArea ? bulletSizeMultiplier * bulletSizeMultiplier : 1.0f;
	const float power = BASE_SHOT_RECOIL * recoilMultiplier * sizeRecoil * shotRecoilMultiplier;
	AddKnockback(direction * -1.0f, power);
}

void Player::ResetInputAfterPause()
{
	m_autoSpinKeyHeld = (GetAsyncKeyState('C') & 0x8000) != 0;
#ifdef _DEBUG
	m_debugLevelUpKeyPressed = (GetAsyncKeyState(VK_F2) & 0x8000) != 0;
#endif
	m_tankWeapon.ResetInputAfterPause();
}

#ifdef _DEBUG
void Player::DebugLevelUp()
{
	if (m_health.IsDead() || m_progress.GetLevel() >= 45)
		return;
	const int experience = m_progress.GetRequiredExperience() - m_progress.GetCurrentExperience();
	if (experience > 0)
		m_progress.AddExperience(experience);
}
#endif

bool Player::Start()
{
	m_charaCon.Init(20.0f, 100.0f, m_position);

	m_tankVisual.Init();
	m_muzzleSmoke.Init();
	m_growthEffect.Init(m_progress.GetLevel(), static_cast<int>(m_evolution.GetCurrentClass()));

	// Diep.io風の初期HP
	// Lv1 = 50
	m_health.SetMaxHP(m_stats.GetMaxHealthValue(m_progress.GetLevel()));

	m_previousTankClass = m_evolution.GetCurrentClass();

	m_tankVisual.Update(m_position, g_camera3D->GetForward());

	return true;
}

// Update
void Player::Update()
{
	m_muzzleSmoke.Update(g_gameTime->GetFrameDeltaTime());
	m_growthEffect.Update(g_gameTime->GetFrameDeltaTime(), !m_health.IsDead());

	if (m_health.IsDead())
	{
		return;
	}

	const auto* boss = FindGO<DefenderBoss>("defenderBoss");
	if (boss && boss->IsDefeated())
		return;

	const float deltaTime = g_gameTime->GetFrameDeltaTime();

	// F2 デバッグレベルアップ
#ifdef _DEBUG
	const bool debugLevelUpKey = GetForegroundWindow() == g_hWnd && (GetAsyncKeyState(VK_F2) & 0x8000) != 0;
	if ((debugLevelUpKey && !m_debugLevelUpKeyPressed) || ControllerInput::Pressed(XINPUT_GAMEPAD_X))
		DebugLevelUp();
	m_debugLevelUpKeyPressed = debugLevelUpKey;
#endif

	// Diep.io風
	// レベルによる最大HP増加
	// Lv1 = 50
	// 以降1レベルごとに +2
	const int targetMaxHP = m_stats.GetMaxHealthValue(m_progress.GetLevel());

	if (m_health.GetMaxHP() != targetMaxHP)
	{
		m_health.SetMaxHP(targetMaxHP);
	}

	// 小数の通常回復と無被弾時間はHP管理側でまとめて進める。
	m_health.UpdateRegeneration(deltaTime, m_stats.GetHealthRegenPerSecond(m_health.GetMaxHP()));

	// 進化
	m_evolution.Update(m_progress.GetLevel());

	// 進化によるStat変更
	HandleEvolutionStatChanges();

	// 移動
	const Vector3 previousPosition = m_position;
	Move();

	// 低速の位置補正は停止とみなし、照準だけ動かしても解除しない。
	Vector3 travel = m_position - previousPosition;
	travel.y = 0;
	constexpr float STATIONARY_SPEED = 2.0f;
	const float movementThreshold = STATIONARY_SPEED * deltaTime;
	const bool moving = travel.LengthSq() > movementThreshold * movementThreshold;
	const float cloakDuration = GetCloakDuration();
	if (!PlayerEvolution::CanCloak(m_evolution.GetCurrentClass()) || moving)
		m_cloakTime = 0;
	else
		m_cloakTime = std::fmin(cloakDuration, m_cloakTime + deltaTime);

	// レベルによるサイズ
	const int currentLevel = m_progress.GetLevel();

	const float levelScale = TankStatsFormula::GetLevelScale(currentLevel);

	m_tankVisual.SetLevelScale(levelScale);

	m_tankVisual.SetTankClass(m_evolution.GetCurrentClass());

	const bool active = GetForegroundWindow() == g_hWnd;
	const bool controller = ControllerInput::IsCurrent();
	const bool canSpin = active && (controller ? !PlayerEvolutionUI::ControllerHasFocus()
	                                          : (GetAsyncKeyState(VK_RBUTTON) & 0x8000) == 0);
	const bool spinKeyHeld = (GetAsyncKeyState('C') & 0x8000) != 0;
	const bool spinPressed = controller ? ControllerInput::Pressed(XINPUT_GAMEPAD_RIGHT_THUMB)
	                                    : spinKeyHeld && !m_autoSpinKeyHeld;
	m_autoSpinKeyHeld = spinKeyHeld;
	if (canSpin && spinPressed)
	{
		m_autoSpin = !m_autoSpin;
	}

	if (m_autoSpin)
	{
		if (canSpin)
		{
			constexpr float AUTO_SPIN_DEGREES_PER_SECOND = 90.0f;
			Quaternion rotation;
			rotation.SetRotationDeg(Vector3::AxisY, AUTO_SPIN_DEGREES_PER_SECOND * deltaTime);
			rotation.Apply(m_aimDirection);
			m_aimDirection.y = 0.0f;
			m_aimDirection.Normalize();
		}
	}
	else
	{
		Vector3 cameraAim = g_camera3D->GetForward();
		cameraAim.y = 0.0f;
		if (cameraAim.LengthSq() > 0.0001f)
		{
			cameraAim.Normalize();
			m_aimDirection = cameraAim;
		}
	}
	const Vector3& aimDirection = m_aimDirection;

	// 見た目
	m_tankVisual.Update(m_position, aimDirection);

	// 接触
	m_contact.Update(*this);

	if (m_health.IsDead())
	{
		return;
	}

	// 射撃
	m_tankWeapon.Update(m_position, aimDirection);
	if (PlayerEvolution::GetPeripheralTurretCount(m_evolution.GetCurrentClass()) > 0)
		m_tankVisual.UpdatePeripheralTurrets(m_position, m_autoSpin ? aimDirection : Vector3::AxisZ,
		                                    &m_tankWeapon.GetPeripheralTurretDirections());
	if (m_evolution.GetCurrentClass() == PlayerEvolution::AutoSmasher ||
	    m_evolution.GetCurrentClass() == PlayerEvolution::AutoTrapper ||
	    m_evolution.GetCurrentClass() == PlayerEvolution::AutoGunner)
		m_tankVisual.UpdateAutoTurret(m_position, m_tankWeapon.GetAutoTurretDirection());

	// 機体ごとの停止時間で消え、解除時は短いフェードで元に戻る。
	constexpr float REVEAL_DURATION = 0.35f;
	const float targetOpacity = 1.0f - m_cloakTime / cloakDuration;
	if (m_cloakOpacity > targetOpacity)
		m_cloakOpacity = std::fmax(targetOpacity, m_cloakOpacity - deltaTime / cloakDuration);
	else
		m_cloakOpacity = std::fmin(targetOpacity, m_cloakOpacity + deltaTime / REVEAL_DURATION);

	m_growthEffect.Observe(m_progress.GetLevel(), static_cast<int>(m_evolution.GetCurrentClass()));
}

// HandleEvolutionStatChanges
void Player::HandleEvolutionStatChanges()
{
	const PlayerEvolution::TankClass currentClass = m_evolution.GetCurrentClass();

	if (currentClass == m_previousTankClass)
	{
		return;
	}

	// Smasherへ進化
	if (currentClass == PlayerEvolution::Smasher)
	{
		const int refundPoints = m_stats.ResetBulletStats();

		m_progress.AddUpgradePoints(refundPoints);

		m_health.SetMaxHP(m_stats.GetMaxHealthValue(m_progress.GetLevel()));

		char message[128];

		sprintf_s(message, "Evolved to Smasher. Refunded %d upgrade points.\n", refundPoints);

		OutputDebugStringA(message);
	}

	m_previousTankClass = currentClass;
}

// Move
void Player::Move()
{
	const float deltaTime = g_gameTime->GetFrameDeltaTime();

	const float maxMoveSpeed = 150.0f * m_stats.GetMovementSpeedMultiplier(m_progress.GetLevel());

	float x = 0.0f;

	float z = 0.0f;

	if (GetAsyncKeyState('W') & 0x8000)
	{
		z += 1.0f;
	}

	if (GetAsyncKeyState('S') & 0x8000)
	{
		z -= 1.0f;
	}

	if (GetAsyncKeyState('A') & 0x8000)
	{
		x -= 1.0f;
	}

	if (GetAsyncKeyState('D') & 0x8000)
	{
		x += 1.0f;
	}

	// Diep.io風の慣性
	if (ControllerInput::IsCurrent())
	{
		const auto stick = ControllerInput::Move();
		x = stick.x;
		z = stick.y;
	}
	const float inputStrength = std::fmin(1.0f, std::sqrt(x * x + z * z));
	const float friction = std::pow(0.9f, deltaTime / 0.04f);

	m_moveSpeed.x *= friction;

	m_moveSpeed.z *= friction;

	if (x != 0.0f || z != 0.0f)
	{
		Vector3 forward = g_camera3D->GetForward();

		forward.y = 0.0f;

		const float forwardLengthSquared = forward.x * forward.x + forward.z * forward.z;

		if (forwardLengthSquared > 0.0001f)
		{
			forward.Normalize();
		}

		Vector3 right = g_camera3D->GetRight();

		right.y = 0.0f;

		const float rightLengthSquared = right.x * right.x + right.z * right.z;

		if (rightLengthSquared > 0.0001f)
		{
			right.Normalize();
		}

		Vector3 moveDirection = forward * z + right * x;

		const float moveLengthSquared = moveDirection.x * moveDirection.x + moveDirection.z * moveDirection.z;

		if (moveLengthSquared > 0.0001f)
		{
			moveDirection.Normalize();

			const float acceleration = maxMoveSpeed * inputStrength * (1.0f - friction);

			m_moveSpeed.x += moveDirection.x * acceleration;

			m_moveSpeed.z += moveDirection.z * acceleration;
		}
	}

	if (std::fabs(m_moveSpeed.x) < 0.01f)
	{
		m_moveSpeed.x = 0.0f;
	}

	if (std::fabs(m_moveSpeed.z) < 0.01f)
	{
		m_moveSpeed.z = 0.0f;
	}

	// 重力
	m_moveSpeed.y -= 980.0f * deltaTime;

	// 移動
	m_position = m_charaCon.Execute(m_moveSpeed, deltaTime);

	if (m_charaCon.IsOnGround())
	{
		m_moveSpeed.y = 0.0f;
	}
}

// Render
void Player::Render(RenderContext& rc)
{
	m_tankVisual.Render(rc, m_health.IsDead() ? 1.0f : m_cloakOpacity);
	m_muzzleSmoke.Draw();
	if (!m_health.IsDead())
	{
		m_growthEffect.Draw(m_position, GetLevelScale());
	}
}
