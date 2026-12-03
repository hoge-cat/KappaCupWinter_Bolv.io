
#pragma once

/// <summary>
/// 読み込み中の画面を表示する。
/// </summary>
class LoadingScreen : public IGameObject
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
	SpriteRender m_background;
	SpriteRender m_logo;
	SpriteRender m_loadingTrack;
	SpriteRender m_loadingIndicator;
	FontRender m_hintFont;
	float m_elapsed = 0.0f;
	FontRender m_loadingFont;
};
