#pragma once
#include "ShapeBox.h"

/// <summary>
/// 種類ごとの図形をまとめて描画する。
/// </summary>
class ShapeBoxRenderer : public IGameObject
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
	static const int MAX_INSTANCE = 200;

	static constexpr int TYPE_COUNT = static_cast<int>(ShapeBox::Type::Count);
	ModelRender m_modelRender[TYPE_COUNT];

	int m_previousInstanceCount[TYPE_COUNT] = {};
};