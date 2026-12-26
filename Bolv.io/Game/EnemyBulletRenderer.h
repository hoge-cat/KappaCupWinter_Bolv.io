#pragma once

/// <summary>
/// 敵の弾をまとめて描画する。
/// </summary>
class EnemyBulletRenderer : public IGameObject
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

	static constexpr int AUXILIARY_CAPACITY = 256;
	static constexpr int BATCH_COUNT = 5;
	ModelRender m_models[BATCH_COUNT];
	int m_previousCounts[BATCH_COUNT] = {};
	ModelRender m_factoryBarrels;
	ModelRender m_skimmerBarrels;
	ModelRender m_rocketNozzles;
	int m_previousSkimmerBarrels = 0;
	int m_previousRocketNozzles = 0;
};
