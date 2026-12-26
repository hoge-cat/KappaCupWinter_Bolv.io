#pragma once

#include "TankVisual.h"
#include <memory>
#include <vector>

/// <summary>プレイヤーと同じ戦車モデルを敵色で描画する。</summary>
class EnemyRenderer : public IGameObject
{
public:
	void Render(RenderContext& rc) override;

private:
	std::vector<std::unique_ptr<TankVisual>> m_visuals;
};
