#pragma once
#include <array>
#include "SettingsUI.h"

/// <summary>
/// ポーズ画面の表示と選択を処理する。
/// </summary>
class PauseUI : public IGameObject
{
public:
	enum class Action
	{
		None,
		Resume,
		Settings,
		Restart,
		Title
	};
	/// <summary>
	/// 初期化する。
	/// </summary>
	bool Start();

	/// <summary>
	/// ポーズ中も更新するかを返す。
	/// </summary>
	bool RunsWhilePaused() const override
	{
		return true;
	}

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
	bool SettingsOwnsInput();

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
	static constexpr int BUTTON_COUNT = 4;
	SettingsUI m_settings;
	bool m_settingsJustClosed = false;
	SpriteRender m_background;
	SpriteRender m_panel;
	std::array<SpriteRender, BUTTON_COUNT> m_borders;
	std::array<SpriteRender, BUTTON_COUNT> m_fills;
	std::array<FontRender, BUTTON_COUNT> m_labels;
	FontRender m_heading;
	FontRender m_hint;
	int m_selected = 0;
	Action m_action = Action::None;
	POINT m_lastMouse = {};
	bool m_wasMousePressed = false;
	bool m_wasEnterPressed = false;
	int m_navigationDirection = 0;
	float m_navigationCooldown = 0;
	float m_navigationRepeat = 0;
	bool m_navigationBlocked = false;
};
