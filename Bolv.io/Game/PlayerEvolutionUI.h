#pragma once
#include "PlayerEvolution.h"

class Player;

/// <summary>
/// 進化候補のカード表示・クリック選択・保留を処理する。
/// 進化条件はPlayerEvolutionへ問い合わせる。
/// </summary>
class PlayerEvolutionUI : public IGameObject
{
public:
	/// <summary>進化カードと戦車の上面プレビューを初期化する。</summary>
	bool Start();
	/// <summary>候補の表示と入力を更新する。</summary>
	void Update();
	/// <summary>カードを描画する。</summary>
	void Render(RenderContext& rc);

	/// <summary>ポーズ解除時にクリックの持ち越しを防ぐ。</summary>
	void ResetInputAfterPause()
	{
		m_leftMousePressed = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
	}

	/// <summary>進化UIの上にポインターがある間は戦車の射撃を止める。</summary>
	static bool PointerBlocksShooting();
	static bool ControllerHasFocus();

private:
	static const int MAX_OPTION_COUNT = 8;
	static const int PREVIEW_COUNT = PlayerEvolution::GunnerTrapper + 1;
	static constexpr float CARD_SIZE = 140.0f;
	static constexpr float CARD_SPACING = 154.0f;

	/// <summary>操作可能なゲーム状態か確認する。</summary>
	bool CanAcceptInput() const;
	/// <summary>2列に配置したカードの中心を求める。</summary>
	Vector3 OptionCenter(int index) const;
	/// <summary>カードの行数に合わせて保留ボタンの位置を求める。</summary>
	Vector3 IgnoreCenter(int optionCount) const;
	/// <summary>クライアント座標をUI座標へ変換し、矩形内か判定する。</summary>
	bool IsMouseOver(const Vector3& center, float width, float height) const;
	/// <summary>現在表示中のカードまたは保留ボタンの上か判定する。</summary>
	bool IsMouseOverControls() const;
	/// <summary>閉じたカードを再表示する左上の領域にカーソルがあるか判定する。</summary>
	bool IsMouseOverRecallArea() const;
	/// <summary>候補名・上面画像・色を更新する。</summary>
	void UpdateCards();
	/// <summary>有効なカードへの進化、または進化の保留を実行する。</summary>
	void SelectCard(int index);

	Player* m_player = nullptr;
	FontRender m_titleFontRender;
	FontRender m_optionFontRender[MAX_OPTION_COUNT];
	FontRender m_ignoreFontRender;
	SpriteRender m_cardBackground[MAX_OPTION_COUNT];
	SpriteRender m_cardFill[MAX_OPTION_COUNT];
	SpriteRender m_cardShade[MAX_OPTION_COUNT];
	SpriteRender m_tankPreview[PREVIEW_COUNT];
	SpriteRender m_ignoreBorder;
	SpriteRender m_ignoreFill;
	int m_optionCount = 0;
	int m_selectedCard = 0;
	bool m_controllerFocused = false;
	bool m_controllerConsumedSelection = false;
	bool m_leftMousePressed = false;
};
