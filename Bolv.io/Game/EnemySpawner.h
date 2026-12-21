#pragma once

#include <vector>
#include <random>

#include "EnemyEvolution.h"

class Enemy;
class Player;

/// <summary>
/// 敵戦車の生成と個体数を管理する。
/// </summary>
class EnemySpawner
{
public:
	/// <summary>
	/// 毎フレームの処理を更新する。
	/// </summary>
	void Update(const Player& player, bool pentagonControl);
	void StartPentagonControl() { m_spawnTimer = 6.0f; }

	/// <summary>
	/// 登録されている情報を消去する。
	/// </summary>
	void Clear();
	bool SpawnForInspection(const Player& player, PlayerEvolution::TankClass tank, bool ram);
	int GetEnemyCount() const { return static_cast<int>(m_enemies.size()); }
	bool IsRandomSpawnEnabled() const { return m_randomSpawnEnabled; }
	void SetRandomSpawnEnabled(bool enabled) { m_randomSpawnEnabled = enabled; }

private:
	/// <summary>
	/// オブジェクトを生成する。
	/// </summary>
	bool Spawn(const Player& player, bool pentagonControl);

	/// <summary>
	/// 撃破された敵を管理対象から外す。
	/// </summary>
	void RemoveDeadEnemies();

	/// <summary>
	/// 出現させる敵のレベルを決める。
	/// </summary>
	int GenerateEnemyLevel(int playerLevel);

	/// <summary>
	/// 敵の能力配分を選ぶ。
	/// </summary>
	EnemyEvolution::BuildType GenerateBuildType();

private:
	std::vector<Enemy*> m_enemies;

	std::mt19937 m_random{std::random_device{}()};

	float m_spawnTimer = 5.0f;

	float m_spawnInterval = 5.0f;
	bool m_randomSpawnEnabled = true;

	static constexpr int MAX_ENEMIES = 5;
};
