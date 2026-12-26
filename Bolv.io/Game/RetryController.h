#pragma once

#include "PlayerEvolution.h"

/// <summary>
/// タイトル・プレイ・結果画面の遷移を管理する。
/// </summary>
class RetryController
{
public:
	/// <summary>
	/// 初期化する。
	/// </summary>
	void Start();
	/// <summary>
	/// 毎フレームの処理を更新する。
	/// </summary>
	void Update();

private:
	enum class State
	{
		Title,
		Loading,
		WaitingForGameReady,
		Playing,
		Paused,
		Inspecting,
		ClearResult,
		WaitingForDeletion
	};

	/// <summary>
	/// タイトル画面を生成する。
	/// </summary>
	void CreateTitleScene();
	/// <summary>
	/// 現在のシーンを終了する。
	/// </summary>
	void ClearCurrentScene();
	/// <summary>
	/// 前のシーンのオブジェクトが削除されたか判定する。
	/// </summary>
	bool AreOldObjectsDeleted() const;

	State m_state = State::Title;
	State m_nextState = State::Playing;

	bool m_wasEnterPressed = false;
	bool m_wasRPressed = false;
	bool m_wasTPressed = false;
	bool m_wasF3Pressed = false;
	bool m_wasEscapePressed = false;
	int m_clearScore = 0;
	int m_clearLevel = 1;
	float m_playSeconds = 0.0f;
	std::vector<PlayerEvolution::TankClass> m_clearEvolutionHistory;

	// ロード画面を最低1フレーム表示するための管理
	int m_loadingFrames = 0;
};
