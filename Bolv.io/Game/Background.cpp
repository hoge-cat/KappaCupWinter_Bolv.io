#include "stdafx.h"
#include "Background.h"
#include "ArenaBounds.h"

Background::Background()
{
}

Background::~Background()
{
}

bool Background::Start()
{
	m_sky.Init();
	// 地面
	m_modelRender.Init("Assets/modelData/ground.tkm", nullptr, 0, enModelUpAxisZ, true, 1, false,
	                   "Assets/shader/ArenaSurface.fx");

	m_modelRender.Update();

	// 地面の物理オブジェクト
	m_phyStaticObject.CreateFromModel(m_modelRender.GetModel(), m_modelRender.GetModel().GetWorldMatrix());

	// 外周の壁
	CreateWalls();

	return true;
}

void Background::CreateWalls()
{
	// 内側の範囲は
	// X・Zともに -1500 ～ 1500。
	// 元モデルは
	// 100 × 100 × 100。
	// 底面中央が原点。
	constexpr float center = ArenaBounds::HALF_SIZE + ArenaBounds::WALL_THICKNESS * 0.5f;
	constexpr float outerWidth = 2.0f * (ArenaBounds::HALF_SIZE + ArenaBounds::WALL_THICKNESS) / 100.0f;
	constexpr float innerWidth = 2.0f * ArenaBounds::HALF_SIZE / 100.0f;
	constexpr float thickness = ArenaBounds::WALL_THICKNESS / 100.0f;
	constexpr float height = ArenaBounds::WALL_HEIGHT / 100.0f;
	// 奥
	m_walls[0].Init(Vector3(0.0f, 0.0f, center), Vector3(outerWidth, height, thickness));

	// 手前
	m_walls[1].Init(Vector3(0.0f, 0.0f, -center), Vector3(outerWidth, height, thickness));

	// 右
	m_walls[2].Init(Vector3(center, 0.0f, 0.0f), Vector3(thickness, height, innerWidth));

	// 左
	m_walls[3].Init(Vector3(-center, 0.0f, 0.0f), Vector3(thickness, height, innerWidth));
}

void Background::Render(RenderContext& rc)
{
	m_sky.Draw(rc);
	// 地面。
	m_modelRender.Draw(rc);

	// 外周の壁。
	for (StageWall& wall : m_walls)
	{
		wall.Render(rc);
	}
}