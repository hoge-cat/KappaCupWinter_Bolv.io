#pragma once

class Player;

// Player進化UI
// 現在選択可能な進化先を
// PlayerEvolutionから取得して一覧表示する。
// Level15 / Level30等をUI側で直接判断しない。
// 進化条件はPlayerEvolution側へ集約する。
/// <summary>
/// 進化候補の表示と選択を処理する。
/// </summary>
class PlayerEvolutionUI : public IGameObject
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
	/// ポーズ解除時の入力状態を初期化する。
	/// </summary>
	void ResetInputAfterPause()
	{
		m_leftMousePressed = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
	}

	/// <summary>
	/// 画面へ描画する。
	/// </summary>
	void Render(RenderContext& rc);

private:
	// 表示可能な最大候補数
	// 今後進化先が増えても対応しやすいよう
	// 少し余裕を持たせる。
	static const int MAX_OPTION_COUNT = 8;

	// UI位置
	static constexpr float OPTION_X = 330.0f;

	static constexpr float OPTION_START_Y = -225.0f;

	static constexpr float OPTION_INTERVAL_Y = 36.0f;

private:
	// 現在の候補をUIへ反映
	/// <summary>
	/// 選択肢の表示文字を更新する。
	/// </summary>
	void UpdateOptionTexts();

	/// <summary>
	/// 選択肢の中心位置を求める。
	/// </summary>
	Vector3 OptionCenter(int index) const
	{
		return Vector3(-830.0f + (index % 2) * 180.0f, 420.0f - (index / 2) * 104.0f, 0.0f);
	}

	SpriteRender m_cardBackground[MAX_OPTION_COUNT];
	SpriteRender m_cardFill[MAX_OPTION_COUNT];

	// Hover色更新
	/// <summary>
	/// マウス位置に応じて項目の色を更新する。
	/// </summary>
	void UpdateHoverColors();

	// クリック処理
	/// <summary>
	/// 進化候補の選択を処理する。
	/// </summary>
	void HandleEvolutionSelection();

	// TankClass → 表示名
	/// <summary>
	/// 戦車名を取得する。
	/// </summary>
	const wchar_t* GetTankClassName(int optionIndex) const;

	// マウスが選択肢上にあるか
	/// <summary>
	/// マウスが選択肢の上にあるか判定する。
	/// </summary>
	bool IsMouseOverOption(int optionIndex) const;

private:
	// Player
	Player* m_player = nullptr;

	// Title
	FontRender m_titleFontRender;

	// Options
	FontRender m_optionFontRender[MAX_OPTION_COUNT];

	// 現在表示中の候補数
	int m_optionCount = 0;

	// Mouse
	bool m_leftMousePressed = false;
};