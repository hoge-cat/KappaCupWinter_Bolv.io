#pragma once

/// <summary>
/// プレイヤーのトラップをまとめて描画する。
/// </summary>
class TrapRenderer : public IGameObject
{
public:
	/// <summary>
	/// 初期化する。
	/// </summary>
	bool Start();

	/// <summary>
	/// 画面へ描画する。
	/// </summary>
	void Render(RenderContext& rc);

private:
	// 最大描画数
	// Player Trapだけならかなり余裕あり。
	// 後でEnemyTrapは別Rendererにする。
	static const int MAX_INSTANCE = 1000;

	// Trapモデル
	ModelRender m_modelRender;

	// 前フレームの使用数
	int m_previousInstanceCount = 0;
};