#pragma once
#include <array>
#include "PlayerStats.h"

class Player;

/// <summary>
/// 能力強化の表示と入力を処理する。
/// </summary>
class PlayerUpgradeUI : public IGameObject
{
public:
	~PlayerUpgradeUI();
	/// <summary>
	/// 初期化する。
	/// </summary>
	bool Start();
	/// <summary>
	/// ウィンドウメッセージを処理する。
	/// </summary>
	static void HandleWindowMessage(UINT message, WPARAM key, LPARAM parameter);
	/// <summary>
	/// UI操作中に射撃を止めるか判定する。
	/// </summary>
	static bool PointerBlocksShooting();
	/// <summary>
	/// 毎フレームの処理を更新する。
	/// </summary>
	void Update();
	/// <summary>
	/// 画面へ描画する。
	/// </summary>
	void Render(RenderContext& rc);

private:
	// 表示を更新する。
	/// <summary>
	/// 表示文字を更新する。
	/// </summary>
	void UpdateText();
	/// <summary>
	/// 次の入力を受け付けられるか判定する。
	/// </summary>
	bool CanAcceptInput() const;
	/// <summary>
	/// 強化項目の数を取得する。
	/// </summary>
	int GetRowCount() const;
	/// <summary>
	/// 表示行に対応する能力の種類を取得する。
	/// </summary>
	PlayerStats::StatType GetStatType(int row) const;
	/// <summary>
	/// 指定した行の能力を強化できるか判定する。
	/// </summary>
	bool CanUpgradeRow(int row) const;
	/// <summary>
	/// 指定した位置が範囲内か判定する。
	/// </summary>
	int HitTest(float x, float y, bool plusOnly) const;
	/// <summary>
	/// 強化入力を受け付ける。
	/// </summary>
	void QueueUpgrade(int row);
	int m_selectedRow = 0;
	static PlayerUpgradeUI* s_inputTarget;
	std::array<PlayerStats::StatType, 32> m_requests;
	int m_requestCount = 0;
	bool m_clickCaptured = false;

private:
	Player* m_player = nullptr;

	static const int STAT_COUNT = 8;

	FontRender m_statFontRender[STAT_COUNT];

	FontRender m_pointFontRender;
	SpriteRender m_statBackground[STAT_COUNT];
	SpriteRender m_statFill[STAT_COUNT];
	SpriteRender m_plusBackground[STAT_COUNT];
	FontRender m_plusFont[STAT_COUNT];
	FontRender m_hintFontRender;
};