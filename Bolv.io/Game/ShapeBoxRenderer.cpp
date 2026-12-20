#include "stdafx.h"
#include "ShapeBoxRenderer.h"

bool ShapeBoxRenderer::Start()
{
	const char* models[TYPE_COUNT] = {"Assets/modelData/shape/ShapeBox.tkm", "Assets/modelData/shape/ShapeTriangle.tkm",
	                                  "Assets/modelData/shape/ShapePentagon.tkm", "Assets/modelData/shape/ShapeTriangle.tkm",
	                                  "Assets/modelData/shape/ShapeTriangle.tkm", "Assets/modelData/shape/ShapePentagon.tkm"};
	// 種類ごとにまとめて描画し、図形数が増えても描画呼び出しを抑える。
	for (int batch = 0; batch < BATCH_COUNT; ++batch)
	{
		const bool rare = batch >= TYPE_COUNT;
		const int type = rare ? batch - TYPE_COUNT : batch;
		const char* shader = rare ? "Assets/shader/preProcess/RareShapeSurface.fx"
		    : ShapeBox::IsCrasherType(static_cast<ShapeBox::Type>(type)) ? "Assets/shader/preProcess/CrasherSurface.fx" : nullptr;
		if (shader)
			m_modelRender[batch].Init(models[type], nullptr, 0, EnModelUpAxis::enModelUpAxisY, true, MAX_INSTANCE, false, shader);
		else
			m_modelRender[batch].Init(models[type], nullptr, 0, EnModelUpAxis::enModelUpAxisY, true, MAX_INSTANCE, false);
		for (int i = 0; i < MAX_INSTANCE; ++i)
		{
			m_modelRender[batch].RemoveInstance(i);
		}
	}
	return true;
}

void ShapeBoxRenderer::Render(RenderContext& rc)
{
	int counts[BATCH_COUNT] = {};
	QueryGOs<ShapeBox>("shapeBox",
	                   [&](ShapeBox* shape)
	                   {
		                   if (!shape || !shape->IsAlive())
		                   {
			                   return true;
		                   }
		                   const int batch = static_cast<int>(shape->GetType()) + (shape->IsRare() ? TYPE_COUNT : 0);
		                   if (counts[batch] >= MAX_INSTANCE)
		                   {
			                   return true;
		                   }
		                   const float scale = shape->GetRenderScale();
		                   m_modelRender[batch].UpdateInstancingData(counts[batch]++, shape->GetRenderPosition(),
		                                                            shape->GetRotation(), Vector3(scale, scale, scale));
		                   return true;
	                   });
	for (int batch = 0; batch < BATCH_COUNT; ++batch)
	{
		// 破壊された図形など、今フレームで使わないインスタンスを消す。
		for (int i = counts[batch]; i < m_previousInstanceCount[batch]; ++i)
		{
			m_modelRender[batch].RemoveInstance(i);
		}
		m_previousInstanceCount[batch] = counts[batch];
		if (counts[batch] > 0)
			m_modelRender[batch].Draw(rc);
	}
}
