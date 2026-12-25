#pragma once

class Enemy;

/// <summary>
/// 敵戦車の本体と砲身を描画する。
/// </summary>
class EnemyRenderer : public IGameObject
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
	static const int MAX_INSTANCE = 500;

	// 本体
	ModelRender m_bodyRender;

	// 通常砲身
	// Basic / Twin / Sniper / Flank Guard /
	// Sprayerの小砲身で使用。
	ModelRender m_barrelRender1;

	ModelRender m_barrelRender2;
	static constexpr int PATTERN_BARREL_CAPACITY = 64;
	ModelRender m_patternBarrels;
	int m_previousPatternBarrels = 0;
	void InitSpecialModels();
	void DrawSpecialModels(RenderContext& rc);
	void AppendSpecialModels(const Enemy& enemy, int slot, const Vector3& position, const Vector3& direction, float scale);
	void ClearSpecialBody(int slot);
	static constexpr int SPECIAL_CAPACITY = 64;
	ModelRender m_specialBarrels[3];
	ModelRender m_squareBodies;
	ModelRender m_landmineShell;
	int m_specialCounts[3] = {};
	int m_previousSpecialCounts[3] = {};

	// Machine Gun / Sprayer主砲
	ModelRender m_machineGunBarrelRender;

	// Smasher六角外装
	ModelRender m_smasherShellRender;
	ModelRender m_spikeShellRender;

	int m_previousInstanceCount = 0;

	// Smasher回転
	float m_smasherRotationDeg = 0.0f;
	float m_landmineRotationDeg = 0.0f;
};
