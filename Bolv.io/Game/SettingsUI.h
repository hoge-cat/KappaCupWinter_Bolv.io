#pragma once
#include <array>

/// <summary>
/// 音量と画面表示を変更する設定画面を管理する。
/// </summary>
class SettingsUI
{
public:
	/// <summary>
	/// 初期化する。
	/// </summary>
	void Start(bool showGear = true);
	/// <summary>
	/// 画面を開く。
	/// </summary>
	void Open();

	/// <summary>
	/// 画面が開いているか判定する。
	/// </summary>
	bool IsOpen() const
	{
		return m_open;
	}

	/// <summary>
	/// 設定ボタンが押されたか判定する。
	/// </summary>
	bool HitGear(float x, float y) const;
	/// <summary>
	/// 設定ボタンの選択状態を設定する。
	/// </summary>
	void SetGearSelected(bool selected);
	/// <summary>
	/// 毎フレームの処理を更新する。
	/// </summary>
	void Update();
	/// <summary>
	/// 画面へ描画する。
	/// </summary>
	void Render(RenderContext& rc);

private:
	/// <summary>
	/// 表示内容を現在の状態に合わせる。
	/// </summary>
	void Refresh();
	/// <summary>
	/// 画面を閉じる。
	/// </summary>
	void Close();
	/// <summary>
	/// 指定した位置にある表示行を調べる。
	/// </summary>
	int HitRow(float x, float y) const;
	static constexpr int CLOSE_ROW = 7;
	static constexpr int ROW_COUNT = CLOSE_ROW + 1;
	static constexpr int SLIDER_COUNT = 5;
	SpriteRender m_gear, m_overlay, m_panel;
	std::array<SpriteRender, ROW_COUNT> m_rows;
	std::array<SpriteRender, SLIDER_COUNT> m_tracks, m_fills, m_knobs;
	std::array<FontRender, ROW_COUNT> m_labels;
	std::array<FontRender, SLIDER_COUNT> m_values;
	FontRender m_heading, m_mode, m_notice, m_vibration;
	bool m_open = false;
	bool m_showGear = true;
	bool m_saveFailureAcknowledged = false;
	bool m_wasMouse = false, m_wasConfirm = false, m_wasEscape = false;
	bool m_blocked = true;
	int m_selected = 0, m_drag = -1;
	int m_lastNavigation = 0, m_lastAdjustment = 0;
	float m_navigationTimer = 0, m_adjustmentTimer = 0;
	POINT m_lastMouse = {};
};
