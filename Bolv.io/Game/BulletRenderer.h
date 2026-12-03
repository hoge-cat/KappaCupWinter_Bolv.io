#pragma once

/// <summary>
/// プレイヤーの弾をまとめて描画する。
/// </summary>
class BulletRenderer : public IGameObject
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
	static const int MAX_INSTANCE = 2000;

	ModelRender m_modelRender;

	int m_previousInstanceCount = 0;
};