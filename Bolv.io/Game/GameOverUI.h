#pragma once

class Player;

/// <summary>
/// ゲームオーバー時の結果と選択肢を表示する。
/// </summary>
class GameOverUI : public IGameObject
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
	/// 画面へ描画する。
	/// </summary>
	void Render(RenderContext& rc);

private:
	Player* m_player = nullptr;

	FontRender m_fontRender;
	FontRender m_resultFontRender;

	bool m_resultFixed = false;
	bool m_controllerHint = false;
	SpriteRender m_panelBorder;
	SpriteRender m_panel;
};