#pragma once
#include <array>
#include <deque>
#include <memory>
#include "ArenaSky.h"
#include "TankVisual.h"

/// <summary>
/// ゲームクリア時の結果と選択肢を表示する。
/// </summary>
class ClearResultUI : public IGameObject
{
public:
	enum class Action
	{
		None,
		Retry,
		Title
	};

	/// <summary>
	/// 結果画面に表示する情報を設定する。
	/// </summary>
	void SetResult(int score, int level, float playSeconds, const std::vector<PlayerEvolution::TankClass>& history);

	/// <summary>
	/// 初期化する。
	/// </summary>
	bool Start();
	/// <summary>
	/// 毎フレームの処理を更新する。
	/// </summary>
	void Update();
	/// <summary>
	/// 画面へ描画する。
	/// </summary>
	void Render(RenderContext& rc);
	/// <summary>
	/// 受け付けた決定操作を取り出す。
	/// </summary>
	Action ConsumeAction();

private:
	/// <summary>
	/// 選択状態に応じて色を更新する。
	/// </summary>
	void UpdateColors();
	/// <summary>
	/// 指定した位置が範囲内か判定する。
	/// </summary>
	int HitTest(float x, float y) const;
	/// <summary>
	/// 選択項目の移動を処理する。
	/// </summary>
	void UpdateNavigation(bool up, bool down, bool active, float deltaTime);
	void UpdateShowcase();
	ArenaSky m_sky;
	std::vector<PlayerEvolution::TankClass> m_history;
	std::vector<std::unique_ptr<TankVisual>> m_showcaseTanks;
	std::deque<FontRender> m_showcaseNames;
	std::deque<std::array<SpriteRender, 2>> m_showcaseArrows;
	SpriteRender m_panel;
	SpriteRender m_accent;
	SpriteRender m_header;
	SpriteRender m_divider;
	std::array<SpriteRender, 2> m_statAccents;
	std::array<SpriteRender, 2> m_statPanels;
	std::array<SpriteRender, 2> m_borders;
	std::array<SpriteRender, 2> m_fills;
	std::array<FontRender, 2> m_labels;
	FontRender m_heading;
	FontRender m_time;
	FontRender m_bonus;
	FontRender m_battleScore;
	std::array<FontRender, 2> m_statLabels;
	std::array<FontRender, 2> m_statValues;
	FontRender m_hint;
	float m_revealTime = 0.0f;
	int m_displayedScore = -1;
	int m_score = 0;
	int m_playSeconds = 0;
	int m_timeBonus = 0;
	int m_level = 1;
	int m_selected = 0;
	Action m_action = Action::None;
	POINT m_lastMouse = {};
	bool m_wasMousePressed = false;
	bool m_wasEnterPressed = false;
	bool m_wasRPressed = false;
	bool m_wasTPressed = false;
	int m_navigationDirection = 0;
	float m_navigationCooldown = 0;
	float m_navigationRepeat = 0;
	bool m_navigationBlocked = false;
};
