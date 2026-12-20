#pragma once

#include "PlayerEvolution.h"

class EnemySpawner;
class Game;
class Player;

class EnemyInspectionUI : public IGameObject
{
public:
	void SetContext(Game& game, Player& player, EnemySpawner& spawner);
	bool Start();
	void Update();
	void Render(RenderContext& rc);
	bool RunsWhilePaused() const override { return true; }
	void Open();
	void Close() { m_open = false; }
	bool WantsClose() const { return m_wantsClose; }

private:
	enum Action { Spawn, Build, Invincible, LevelUp, LevelMax, RandomSpawn, ClearEnemies, Resume, ActionCount };
	static constexpr int Columns = 4;
	static constexpr int TankCount = PlayerEvolution::TankClassCount;
	static constexpr int Rows = (TankCount + Columns - 1) / Columns;
	static float TankX(int tank);
	static float TankY(int tank);
	static float ActionY(int action);
	void RunAction(Action action);
	void FocusTankActions();
	void Navigate(int dx, int dy);

	Player* m_player = nullptr;
	Game* m_game = nullptr;
	EnemySpawner* m_spawner = nullptr;
	bool m_open = false;
	bool m_wantsClose = false;
	bool m_ram = false;
	int m_tank = 0;
	int m_action = -1;
	unsigned int m_previousKeys = 0;
	const wchar_t* m_status = L"";
	SpriteRender m_backdrop;
	SpriteRender m_panel;
	SpriteRender m_tanks[TankCount];
	SpriteRender m_actions[ActionCount];
	FontRender m_tankNames[TankCount];
	FontRender m_actionNames[ActionCount];
	FontRender m_title;
	FontRender m_info;
	FontRender m_footer;
};
