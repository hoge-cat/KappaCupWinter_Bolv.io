#pragma once

#include <vector>

class ShapeBox;

/// <summary>
/// 図形の生成と配置を管理する。
/// </summary>
class ShapeSpawner
{
public:
	/// <summary>
	/// 図形を生成して配置する。
	/// </summary>
	void CreateShapes();
	/// <summary>
	/// 登録されている情報を消去する。
	/// </summary>
	void Clear();

private:
	std::vector<ShapeBox*> m_shapes;
};