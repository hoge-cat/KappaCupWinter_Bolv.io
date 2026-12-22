#pragma once

class Player;

/// <summary>
/// プレイヤーを追従するカメラの位置と回転を管理する。
/// </summary>
class GameCamera : public IGameObject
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
	/// マウス入力の基準位置を初期化する。
	/// </summary>
	void ResetMouseInput()
	{
		m_mouseReady = false;
		m_cursorVisible = true;
	}

private:
	/// <summary>
	/// マウス入力からカメラを回転する。
	/// </summary>
	void UpdateMouseRotation(bool rotationLocked);
	void ApplyRotation(float yawDegrees, float pitchDegrees);

	// レベルに応じてカメラ距離を変更する。
	/// <summary>
	/// レベルと戦車の種類に応じてカメラ距離を更新する。
	/// </summary>
	void UpdateLevelDistance();

	Player* m_player = nullptr;

	Vector3 m_scopeOffset = Vector3::Zero;
	Vector3 m_scopeTarget = Vector3::Zero;
	Vector3 m_scopeEntryOffset = Vector3::Zero;
	float m_scopeEntryTime = 0.0f;
	bool m_scopeHeld = false;
	Vector3 m_offset = Vector3(0.0f, 300.0f, -600.0f);

	// Lv1時のカメラ距離。
	float m_baseCameraDistance = 0.0f;

	// カメラ回転用のマウス初期化フラグ。
	bool m_mouseReady = false;

	// 現在カーソルを表示しているか。
	bool m_cursorVisible = false;
};
