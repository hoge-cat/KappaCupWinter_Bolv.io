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
	static constexpr int MAX_SKIMMER_BARRELS = 32;

	ModelRender m_modelRender;
	ModelRender m_skimmerBarrelRender;
	ModelRender m_rocketNozzleRender;
	int m_previousRocketNozzleCount = 0;
	int m_previousSkimmerBarrelCount = 0;
	ModelRender m_droneRender;
	ModelRender m_squareDroneRender;
	ModelRender m_factoryDroneBody;
	ModelRender m_factoryDroneBarrel;
	int m_previousFactoryDroneCount = 0;
	int m_previousSquareDroneCount = 0;
	int m_previousDroneCount = 0;

	int m_previousInstanceCount = 0;
};
