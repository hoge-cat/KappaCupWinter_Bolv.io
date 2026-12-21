#pragma once

#include "ShapeSpawner.h"
#include "EnemySpawner.h"
#include "PentagonControl.h"
#include "CollisionGrid.h"

class Background;
class Player;
class GameCamera;
class ShapeBox;
class PlayerHUD;
class Enemy;
class GameOverUI;
class PlayerUpgradeUI;
class ShapeBoxRenderer;
class PlayerEvolutionUI;
class BulletRenderer;
class EnemyBulletRenderer;
class EnemyRenderer;
class WorldHealthBarRenderer;
class TrapRenderer;
class AudioManager;
class BulletImpact;
class EnemyInspectionUI;
class DefenderBoss;

/// <summary>
/// ゲームシーンの生成・更新・終了を管理する。
/// </summary>
class Game : public IGameObject
{
public:
	Game()
	{
	}

	~Game();

	/// <summary>
	/// 初期化する。
	/// </summary>
	bool Start();
	/// <summary>
	/// 毎フレームの処理を更新する。
	/// </summary>
	void Update();
	/// <summary>
	/// 画面へ描画する。
	/// </summary>
	void Render(RenderContext& rc);

	/// <summary>
	/// ゲームを開始できる状態か判定する。
	/// </summary>
	bool IsReady() const;

	/// <summary>
	/// ゲームがポーズ中か判定する。
	/// </summary>
	bool IsPaused() const
	{
		return m_paused;
	}

	/// <summary>
	/// ゲームのポーズ状態を切り替える。
	/// </summary>
	/// <param name="paused">ポーズを開始する場合はtrue、再開する場合はfalse。</param>
	void SetPaused(bool paused);
	void SetInspectionOpen(bool open);
	bool InspectionWantsClose() const;
	void SetAmbientEnemySpawns(bool enabled);
	/// <summary>
	/// ゲーム中のオブジェクトを削除する。
	/// </summary>
	void ClearGameObjects();
	/// <summary>
	/// ゲーム中のBGMを開始する。
	/// </summary>
	void StartGameBGM();
	/// <summary>
	/// 通常敵の戦闘と出現を停止する。
	/// </summary>
	void StopEnemyCombat();
	bool IsPentagonControlActive() const { return m_defenderBoss && m_pentagonControl.IsActive(); }
	bool IsDefenderEncounterReady() const { return m_defenderBoss && m_pentagonControl.IsComplete(); }
	const PentagonControl& GetPentagonControl() const { return m_pentagonControl; }

private:
	bool m_paused = false;
	EnemyInspectionUI* m_enemyInspectionUI = nullptr;
	DefenderBoss* m_defenderBoss = nullptr;
	BulletImpact* m_bulletImpact = nullptr;
	Background* m_background = nullptr;

	Player* m_player = nullptr;

	GameCamera* m_gameCamera = nullptr;

	PlayerHUD* m_playerHUD = nullptr;

	GameOverUI* m_gameOverUI = nullptr;

	PlayerUpgradeUI* m_playerUpgradeUI = nullptr;

	ShapeBoxRenderer* m_shapeBoxRenderer = nullptr;

	PlayerEvolutionUI* m_playerEvolutionUI = nullptr;

	BulletRenderer* m_bulletRenderer = nullptr;

	EnemyBulletRenderer* m_enemyBulletRenderer = nullptr;

	TrapRenderer* m_trapRenderer = nullptr;

	EnemyRenderer* m_enemyRenderer = nullptr;

	WorldHealthBarRenderer* m_worldHealthBarRenderer = nullptr;

	AudioManager* m_audioManager = nullptr;

	// 衝突判定用Uniform Grid
	CollisionGrid m_collisionGrid;

	ShapeSpawner m_shapeSpawner;
	EnemySpawner m_enemySpawner;
	PentagonControl m_pentagonControl;
};
