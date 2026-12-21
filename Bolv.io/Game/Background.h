#pragma once

#include "StageWall.h"
#include "ArenaSky.h"

/// <summary>
/// ステージの地面と外周の壁を管理する。
/// </summary>
class Background : public IGameObject
{
public:
	Background();
	~Background();

	/// <summary>
	/// 初期化する。
	/// </summary>
	bool Start();
	/// <summary>
	/// 画面へ描画する。
	/// </summary>
	void Render(RenderContext& rc);

private:
	/// <summary>
	/// ステージ外周の壁を生成する。
	/// </summary>
	void CreateWalls();

	ArenaSky m_sky;
	ModelRender m_modelRender;
	ModelRender m_highlightedGround;
	PhysicsStaticObject m_phyStaticObject;

	StageWall m_walls[4];
};
