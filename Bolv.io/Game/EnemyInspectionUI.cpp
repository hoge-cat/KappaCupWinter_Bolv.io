#include "stdafx.h"
#include "EnemyInspectionUI.h"
#include "ControllerInput.h"
#include "EnemyBullet.h"
#include "EnemySpawner.h"
#include "Game.h"
#include "InGameUI.h"
#include "Player.h"
#include "system/system.h"

#include <cmath>
#include <cwchar>

namespace
{
	constexpr float CELL_WIDTH = 244.0f;
	constexpr float CELL_HEIGHT = 48.0f;
	constexpr float ACTION_X = 521.0f;
	constexpr float ACTION_WIDTH = 474.0f;
	constexpr float ACTION_HEIGHT = 62.0f;
	const Vector4 NORMAL(0.08f, 0.14f, 0.20f, 1.0f);
	const Vector4 SELECTED(0.05f, 0.36f, 0.46f, 1.0f);
	const Vector4 FOCUSED(0.12f, 0.51f, 0.62f, 1.0f);
	enum Key : unsigned { Up = 1, Down = 2, Left = 4, Right = 8, Confirm = 16, Mouse = 32, Tab = 64 };

	bool Held(int vk)
	{
		return (GetAsyncKeyState(vk) & 0x8000) != 0;
	}

	unsigned ReadKeys()
	{
		return ((Held(VK_UP) || ControllerInput::MenuUp()) ? Up : 0) |
		       ((Held(VK_DOWN) || ControllerInput::MenuDown()) ? Down : 0) |
		       ((Held(VK_LEFT) || ControllerInput::MenuLeft()) ? Left : 0) |
		       ((Held(VK_RIGHT) || ControllerInput::MenuRight()) ? Right : 0) |
		       ((Held(VK_RETURN) || Held(VK_SPACE) || ControllerInput::Held(XINPUT_GAMEPAD_A)) ? Confirm : 0) |
		       (Held(VK_LBUTTON) ? Mouse : 0) | (Held(VK_TAB) ? Tab : 0);
	}
}

float EnemyInspectionUI::TankX(int tank) { return -625.0f + (tank % Columns) * 255.0f; }
float EnemyInspectionUI::TankY(int tank) { return 283.0f - (tank / Columns) * 54.0f; }
float EnemyInspectionUI::ActionY(int action) { return 276.0f - action * 76.0f; }

void EnemyInspectionUI::SetContext(Game& game, Player& player, EnemySpawner& spawner)
{
	m_game = &game;
	m_player = &player;
	m_spawner = &spawner;
}

bool EnemyInspectionUI::Start()
{
	BolvUI::Rect(m_backdrop, UI_SPACE_WIDTH, UI_SPACE_HEIGHT, 0, 0, Vector4(0, 0, 0, 0.62f));
	BolvUI::Rect(m_panel, 1570, 872, 0, 0, Vector4(0.042f, 0.066f, 0.10f, 1.0f));
	BolvUI::Center(m_title, L"敵機体の確認", 0, 377, 1.15f);
	for (int i = 0; i < TankCount; ++i)
	{
		const auto tank = static_cast<PlayerEvolution::TankClass>(i);
		BolvUI::Rect(m_tanks[i], CELL_WIDTH, CELL_HEIGHT, TankX(i), TankY(i), NORMAL);
		BolvUI::Center(m_tankNames[i], BolvUI::TankName(tank), TankX(i), TankY(i), 0.57f);
	}
	for (int i = 0; i < ActionCount; ++i)
		BolvUI::Rect(m_actions[i], ACTION_WIDTH, ACTION_HEIGHT, ACTION_X, ActionY(i), NORMAL);
	BolvUI::Center(m_footer, L"矢印／十字キー・クリックで選択　Enter／Aで決定　Tabで切替　F2／Esc／Bで閉じる", 0, -393, 0.55f);
	return true;
}

void EnemyInspectionUI::Open()
{
	m_open = true;
	m_wantsClose = false;
	m_previousKeys = ReadKeys();
	g_isCursorVisible = true;
	ClipCursor(nullptr);
	while (ShowCursor(TRUE) < 0) {}
	SetCursor(LoadCursor(nullptr, IDC_ARROW));
}

void EnemyInspectionUI::Navigate(int dx, int dy)
{
	if (m_action >= 0)
	{
		if (dx < 0)
			m_action = -1;
		else if (dy)
			m_action = (m_action + dy + ActionCount) % ActionCount;
		return;
	}
	if (dx > 0 && m_tank % Columns == Columns - 1)
		FocusTankActions();
	else if (dx)
		m_tank = (m_tank / Columns) * Columns + (m_tank % Columns + dx + Columns) % Columns;
	else if (dy)
		m_tank = ((m_tank / Columns + dy + Rows) % Rows) * Columns + m_tank % Columns;
}

void EnemyInspectionUI::FocusTankActions()
{
	const auto tank = static_cast<PlayerEvolution::TankClass>(m_tank);
	m_action = EnemyEvolution::SupportsRammer(tank) ? Build : Spawn;
	m_status = L"";
}

void EnemyInspectionUI::RunAction(Action action)
{
	const auto tank = static_cast<PlayerEvolution::TankClass>(m_tank);
	m_status = L"";
	switch (action)
	{
	case Spawn:
		m_status = m_spawner->SpawnForInspection(*m_player, tank, m_ram)
		    ? L"敵を出現させました" : L"出現できません。敵を消去するか、場所を移動してください";
		break;
	case Build:
		if (EnemyEvolution::SupportsRammer(tank))
			m_ram = !m_ram;
		break;
	case Invincible:
		m_player->SetInvincible(!m_player->IsInvincible());
		break;
	case LevelUp:
		m_player->RaiseInspectionLevel(m_player->GetProgress().GetLevel() + 1);
		break;
	case LevelMax:
		m_player->RaiseInspectionLevel(45);
		break;
	case RandomSpawn:
		m_game->SetAmbientEnemySpawns(!m_spawner->IsRandomSpawnEnabled());
		break;
	case ClearEnemies:
		m_spawner->Clear();
		QueryGOs<EnemyBullet>("enemyBullet", [](EnemyBullet* bullet)
		{
			if (bullet && !bullet->IsBossProjectile())
				bullet->DestroyProjectile();
			return true;
		});
		m_status = L"敵戦車とその弾を消去しました";
		break;
	case Resume:
		m_wantsClose = true;
		break;
	default:
		break;
	}
}

void EnemyInspectionUI::Update()
{
	if (!m_open)
		return;
	const unsigned keys = ReadKeys();
	const unsigned windowPressed = (WasGameInputPressed(VK_UP) ? Up : 0) |
	    (WasGameInputPressed(VK_DOWN) ? Down : 0) |
	    (WasGameInputPressed(VK_LEFT) ? Left : 0) |
	    (WasGameInputPressed(VK_RIGHT) ? Right : 0) |
	    ((WasGameInputPressed(VK_RETURN) || WasGameInputPressed(VK_SPACE)) ? Confirm : 0) |
	    (WasGameInputPressed(VK_LBUTTON) ? Mouse : 0) | (WasGameInputPressed(VK_TAB) ? Tab : 0);
	const unsigned pressed = (keys & ~m_previousKeys) | windowPressed;
	m_previousKeys = keys;
	if (GetForegroundWindow() != g_hWnd)
		return;
	if (pressed & Tab)
	{
		if (m_action < 0)
			FocusTankActions();
		else
			m_action = -1;
	}
	const int dx = ((pressed & Right) != 0) - ((pressed & Left) != 0);
	const int dy = ((pressed & Down) != 0) - ((pressed & Up) != 0);
	Navigate(dx, dy);
	if ((pressed & Confirm) && !(pressed & Mouse))
	{
		if (m_action < 0)
			FocusTankActions();
		else
			RunAction(static_cast<Action>(m_action));
	}
	if (!(pressed & Mouse))
		return;

	POINT point;
	RECT client;
	if (!GetCursorPos(&point) || !ScreenToClient(g_hWnd, &point) || !GetClientRect(g_hWnd, &client) ||
	    client.right <= client.left || client.bottom <= client.top)
		return;
	const float x = point.x * static_cast<float>(UI_SPACE_WIDTH) / (client.right - client.left) - UI_SPACE_WIDTH * 0.5f;
	const float y = UI_SPACE_HEIGHT * 0.5f - point.y * static_cast<float>(UI_SPACE_HEIGHT) / (client.bottom - client.top);
	for (int i = 0; i < TankCount; ++i)
	{
		if (std::fabs(x - TankX(i)) <= CELL_WIDTH * 0.5f && std::fabs(y - TankY(i)) <= CELL_HEIGHT * 0.5f)
		{
			m_tank = i;
			FocusTankActions();
			return;
		}
	}
	if (std::fabs(x - ACTION_X) <= ACTION_WIDTH * 0.5f)
	{
		for (int i = 0; i < ActionCount; ++i)
		{
			if (std::fabs(y - ActionY(i)) <= ACTION_HEIGHT * 0.5f)
			{
				m_action = i;
				RunAction(static_cast<Action>(i));
				return;
			}
		}
	}
}

void EnemyInspectionUI::Render(RenderContext& rc)
{
	if (!m_open)
		return;
	m_backdrop.Draw(rc);
	m_panel.Draw(rc);
	m_title.Draw(rc);
	for (int i = 0; i < TankCount; ++i)
	{
		m_tanks[i].SetMulColor(i != m_tank ? NORMAL : m_action < 0 ? FOCUSED : SELECTED);
		m_tanks[i].Draw(rc);
		m_tankNames[i].Draw(rc);
	}
	const auto tank = static_cast<PlayerEvolution::TankClass>(m_tank);
	const wchar_t* build = PlayerEvolution::HasRamOnlyUpgrades(tank) ? L"型　タックル固定"
	    : !EnemyEvolution::SupportsRammer(tank) ? L"型　標準固定" : m_ram ? L"型　タックル" : L"型　射撃";
	const wchar_t* labels[] = {L"選んだ敵を出現（Lv45）", build,
	    m_player->IsInvincible() ? L"無敵　ON" : L"無敵　OFF", L"自分のレベル +1", L"自分をLv45にする",
	    m_spawner->IsRandomSpawnEnabled() ? L"通常敵・ボス出現　ON" : L"通常敵・ボス出現　OFF", L"敵戦車を消去", L"対戦に戻る"};
	for (int i = 0; i < ActionCount; ++i)
	{
		m_actions[i].SetMulColor(i == m_action ? FOCUSED : NORMAL);
		m_actions[i].Draw(rc);
		BolvUI::Center(m_actionNames[i], labels[i], ACTION_X, ActionY(i), 0.69f);
		m_actionNames[i].Draw(rc);
	}
	wchar_t info[180];
	swprintf_s(info, L"自機 Lv%d　｜　敵 %d体　%s", m_player->GetProgress().GetLevel(), m_spawner->GetEnemyCount(), m_status);
	BolvUI::Center(m_info, info, 0, -351, 0.60f);
	m_info.Draw(rc);
	m_footer.Draw(rc);
}
