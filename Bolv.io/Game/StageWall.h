#pragma once

/// <summary>
/// ステージの外周壁を管理する。
/// </summary>
class StageWall
{
public:
	/// <summary>
	/// 初期状態を設定する。
	/// </summary>
	void Init(const Vector3& position, const Vector3& scale);
	/// <summary>
	/// 画面へ描画する。
	/// </summary>
	void Render(RenderContext& rc);

private:
	ModelRender m_modelRender;
	PhysicsStaticObject m_phyStaticObject;
};