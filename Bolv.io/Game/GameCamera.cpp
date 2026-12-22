#include "stdafx.h"
#include "ControllerInput.h"
#include "GameCamera.h"
#include "GameSettings.h"
#include "RangerSettings.h"
#include "Player.h"
#include "system/system.h"

namespace
{
	constexpr float CONTROLLER_YAW_SPEED = 180.0f;
	constexpr float CONTROLLER_PITCH_SPEED = 120.0f;

	// Sniper
	const float SNIPER_CAMERA_DISTANCE_MULTIPLIER = 1.18f;
	const float SMASHER_CAMERA_DISTANCE_MULTIPLIER = 1.18f;

	// Assassin
	// Sniperよりさらに遠くを見る。
	const float ASSASSIN_CAMERA_DISTANCE_MULTIPLIER = 1.30f;

	// Hunterの視野拡大。倍率は本家の内部値ではなく、既存3Dカメラ用の調整値。
	const float HUNTER_CAMERA_DISTANCE_MULTIPLIER = 1.24f;
} // namespace

// Start
bool GameCamera::Start()
{
	m_player = FindGO<Player>("player");

	g_camera3D->SetNear(1.0f);

	g_camera3D->SetFar(10000.0f);

	// Lv1時のカメラ距離を保存。
	m_baseCameraDistance = m_offset.Length();

	// ゲーム開始時はカーソル非表示。
	g_isCursorVisible = false;

	return true;
}

// Update
void GameCamera::Update()
{
	if (m_player == nullptr)
	{
		return;
	}

	const bool predator = m_player->GetEvolution().GetCurrentClass() == PlayerEvolution::Predator;
	UpdateMouseRotation(predator && m_scopeHeld && ControllerInput::SecondaryHeld());
	const bool scoped = predator && ControllerInput::SecondaryHeld();
	const float deltaTime = g_gameTime->GetFrameDeltaTime();
	if (ControllerInput::IsCurrent() && !(scoped && m_scopeHeld))
	{
		const auto aim = ControllerInput::Aim();
		if (aim.Active())
		{
			const float turnScale = deltaTime * (GameSettings::GetStickSensitivity() / 100.0f);
			ApplyRotation(aim.x * CONTROLLER_YAW_SPEED * turnScale, aim.y * CONTROLLER_PITCH_SPEED * turnScale);
		}
	}

	// レベルと進化先に応じて
	// カメラ距離を変更。
	UpdateLevelDistance();

	Vector3 target = m_player->GetPosition();

	target.y += 50.0f;

	if (scoped)
	{
		if (!m_scopeHeld)
		{
			Vector3 direction(-m_offset.x, 0, -m_offset.z);
			if (m_player->IsAutoSpinEnabled())
				direction = m_player->GetAimDirection();
			direction.Normalize();
			m_scopeTarget = target + direction * 340.0f;
			m_scopeEntryOffset = m_scopeOffset;
			m_scopeEntryTime = 0.0f;
		}
		constexpr float entryDuration = 0.25f;
		m_scopeEntryTime = std::fmin(entryDuration, m_scopeEntryTime + deltaTime);
		const float t = m_scopeEntryTime / entryDuration;
		const float blend = t * t * (3.0f - 2.0f * t);
		m_scopeOffset = m_scopeEntryOffset * (1.0f - blend) + (m_scopeTarget - target) * blend;
	}
	else
	{
		m_scopeOffset *= std::exp(-10.0f * deltaTime);
	}
	m_scopeHeld = scoped;
	target += m_scopeOffset;

	g_camera3D->SetTarget(target);

	g_camera3D->SetPosition(target + m_offset);

	g_camera3D->Update();
}

// レベル・クラスによるカメラ距離
void GameCamera::UpdateLevelDistance()
{
	if (m_player == nullptr)
	{
		return;
	}

	const int currentLevel = m_player->GetProgress().GetLevel();

	// レベルによる距離
	// Lv1  = 1.0倍
	// Lv45 = 約1.22倍
	const float levelDistanceScale = 1.0f + static_cast<float>(currentLevel - 1) * 0.005f;

	// クラスによる距離
	float classDistanceScale = 1.0f;

	const PlayerEvolution::TankClass tankClass = m_player->GetEvolution().GetCurrentClass();

	// Sniper
	if (tankClass == PlayerEvolution::Sniper || tankClass == PlayerEvolution::GunnerTrapper)
	{
		classDistanceScale = SNIPER_CAMERA_DISTANCE_MULTIPLIER;
	}
	else if (PlayerEvolution::IsSmasherFamily(tankClass))
	{
		classDistanceScale = SMASHER_CAMERA_DISTANCE_MULTIPLIER;
	}

	// 2Dの視野倍率をそのまま保証せず、既存3Dカメラの距離へ相対比率を適用する。
	else if (tankClass == PlayerEvolution::Ranger)
	{
		classDistanceScale = RangerSettings::GetCameraDistanceMultiplier(ASSASSIN_CAMERA_DISTANCE_MULTIPLIER);
	}

	// Assassin
	else if (tankClass == PlayerEvolution::Assassin || tankClass == PlayerEvolution::Stalker)
	{
		classDistanceScale = ASSASSIN_CAMERA_DISTANCE_MULTIPLIER;
	}

	else if (tankClass == PlayerEvolution::Hunter || tankClass == PlayerEvolution::Skimmer ||
	         tankClass == PlayerEvolution::Rocketeer || tankClass == PlayerEvolution::Predator ||
	         tankClass == PlayerEvolution::Streamliner)
	{
		classDistanceScale = HUNTER_CAMERA_DISTANCE_MULTIPLIER;
	}

	const float targetDistance = m_baseCameraDistance * levelDistanceScale * classDistanceScale;

	// 現在のカメラ方向を維持
	Vector3 offsetDirection = m_offset;

	const float currentDistance = offsetDirection.Length();

	if (currentDistance <= 0.0001f)
	{
		return;
	}

	offsetDirection.Normalize();

	m_offset = offsetDirection * targetDistance;
}

// マウスによるカメラ回転
void GameCamera::UpdateMouseRotation(bool rotationLocked)
{
	// ゲームが最前面ではない場合
	if (GetForegroundWindow() != g_hWnd)
	{
		m_mouseReady = false;

		return;
	}

	// 右クリック状態
	const bool cursorMode = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;

	// 右クリック中
	// カーソル操作モード
	if (cursorMode)
	{
		if (!m_cursorVisible)
		{
			// カーソル移動制限解除。
			ClipCursor(nullptr);

			// Windows側にも表示状態を伝える。
			g_isCursorVisible = true;

			// 確実に表示。
			while (ShowCursor(TRUE) < 0)
			{
			}

			SetCursor(LoadCursor(NULL, IDC_ARROW));

			m_cursorVisible = true;
		}

		// カーソル操作中は
		// カメラを回さない。
		m_mouseReady = false;

		return;
	}

	// 通常モード
	RECT rect;

	if (!GetClientRect(g_hWnd, &rect))
	{
		return;
	}

	POINT center;

	center.x = (rect.left + rect.right) / 2;

	center.y = (rect.top + rect.bottom) / 2;

	ClientToScreen(g_hWnd, &center);

	// カーソルモードから通常モードへ戻る瞬間
	if (m_cursorVisible)
	{
		g_isCursorVisible = false;

		while (ShowCursor(FALSE) >= 0)
		{
		}

		m_cursorVisible = false;

		SetCursorPos(center.x, center.y);

		m_mouseReady = false;

		return;
	}

	// カメラ回転開始時
	if (!m_mouseReady)
	{
		SetCursorPos(center.x, center.y);

		m_mouseReady = true;

		return;
	}

	// マウス位置取得
	POINT mouse;

	if (!GetCursorPos(&mouse))
	{
		return;
	}

	const float dx = static_cast<float>(mouse.x - center.x);

	const float dy = static_cast<float>(mouse.y - center.y);

	if (ControllerInput::IsCurrent())
	{
		if (std::fabs(dx) <= 2.0f && std::fabs(dy) <= 2.0f)
		{
			SetCursorPos(center.x, center.y);
			return;
		}
		ControllerInput::UseMouseAndKeyboard();
	}

	const float sensitivity = 0.15f * (GameSettings::GetMouseSensitivity() / 100.0f);
	if (!rotationLocked)
		ApplyRotation(dx * sensitivity, -dy * sensitivity);
	SetCursorPos(center.x, center.y);
}

void GameCamera::ApplyRotation(float yawDegrees, float pitchDegrees)
{
	Quaternion rotation;

	// 左右回転
	rotation.SetRotationDeg(Vector3::AxisY, yawDegrees);

	rotation.Apply(m_offset);

	// 上下回転
	const Vector3 beforePitch = m_offset;

	Vector3 right;

	right.Cross(Vector3::AxisY, m_offset);

	right.Normalize();

	rotation.SetRotationDeg(right, pitchDegrees);

	rotation.Apply(m_offset);

	// 上下回転制限
	Vector3 direction = m_offset;

	direction.Normalize();

	if (direction.y < -0.5f || direction.y > 0.9f)
	{
		m_offset = beforePitch;
	}

}
