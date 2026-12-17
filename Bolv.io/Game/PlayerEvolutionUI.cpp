#include "stdafx.h"
#include "ControllerInput.h"
#include "PlayerEvolutionUI.h"
#include "Player.h"
#include "Game.h"
#include "AudioManager.h"
#include "InGameUI.h"
#include "system/system.h"
#include <cmath>

namespace
{
	// 参考画像と同じ順序。段が変わっても位置ごとの色を維持する。
	const Vector4 CARD_COLORS[] = {{0.59f, 0.96f, 0.95f, 1}, {0.69f, 0.97f, 0.48f, 1}, {0.98f, 0.56f, 0.57f, 1},
	                               {1.00f, 0.88f, 0.48f, 1}, {0.58f, 0.70f, 0.97f, 1}, {0.78f, 0.58f, 0.96f, 1},
	                               {0.96f, 0.63f, 0.83f, 1}, {0.59f, 0.96f, 0.95f, 1}};
	// TankClassの列挙順と対応。モデルから生成した上面画像を使用する。
	const char* PREVIEW_FILES[] = {"Assets/sprite/evolution/Basic.dds",      "Assets/sprite/evolution/Twin.dds",
	                               "Assets/sprite/evolution/Sniper.dds",     "Assets/sprite/evolution/MachineGun.dds",
	                               "Assets/sprite/evolution/FlankGuard.dds", "Assets/sprite/evolution/TripleShot.dds",
	                               "Assets/sprite/evolution/QuadTank.dds",   "Assets/sprite/evolution/TwinFlank.dds",
	                               "Assets/sprite/evolution/Assassin.dds",   "Assets/sprite/evolution/Hunter.dds",
	                               "Assets/sprite/evolution/Trapper.dds",    "Assets/sprite/evolution/Smasher.dds",
	                               "Assets/sprite/evolution/Sprayer.dds",    "Assets/sprite/evolution/Destroyer.dds",
	                               "Assets/sprite/evolution/Triplet.dds",    "Assets/sprite/evolution/PentaShot.dds",
	                               "Assets/sprite/evolution/SpreadShot.dds", "Assets/sprite/evolution/OctoTank.dds",
	                               "Assets/sprite/evolution/TripleTwin.dds", "Assets/sprite/evolution/Ranger.dds",
	                               "Assets/sprite/evolution/Stalker.dds", "Assets/sprite/evolution/Predator.dds",
	                               "Assets/sprite/evolution/Streamliner.dds", "Assets/sprite/evolution/Gunner.dds",
	                               "Assets/sprite/evolution/GunnerTrapper.dds", "Assets/sprite/evolution/Annihilator.dds",
	                               "Assets/sprite/evolution/MegaTrapper.dds", "Assets/sprite/evolution/TriTrapper.dds",
	                               "Assets/sprite/evolution/AutoTrapper.dds", "Assets/sprite/evolution/Overtrapper.dds",
	                               "Assets/sprite/evolution/AutoGunner.dds", "Assets/sprite/evolution/Overseer.dds",
	                               "Assets/sprite/evolution/Overlord.dds", "Assets/sprite/evolution/Manager.dds", "Assets/sprite/evolution/Necromancer.dds", "Assets/sprite/evolution/Battleship.dds", "Assets/sprite/evolution/Factory.dds",
	                               "Assets/sprite/evolution/Hybrid.dds", "Assets/sprite/evolution/Auto3.dds",
	                               "Assets/sprite/evolution/Auto5.dds", "Assets/sprite/evolution/Spike.dds",
	                               "Assets/sprite/evolution/Landmine.dds", "Assets/sprite/evolution/AutoSmasher.dds",
	                               "Assets/sprite/evolution/TriAngle.dds", "Assets/sprite/evolution/Booster.dds",
	                               "Assets/sprite/evolution/Fighter.dds", "Assets/sprite/evolution/Skimmer.dds",
	                               "Assets/sprite/evolution/Rocketeer.dds"};
	static_assert(sizeof(PREVIEW_FILES) / sizeof(PREVIEW_FILES[0]) == PlayerEvolution::Rocketeer + 1,
	              "進化先を追加したらプレビューも登録してください。");
}

Vector3 PlayerEvolutionUI::OptionCenter(int index) const
{
	return Vector3(-854.0f + (index % 2) * CARD_SPACING, 315.0f - (index / 2) * CARD_SPACING, 0);
}

Vector3 PlayerEvolutionUI::IgnoreCenter(int optionCount) const
{
	const int rows = (optionCount + 1) / 2;
	const float centerX = optionCount == 1 ? OptionCenter(0).x : -777.0f;
	return Vector3(centerX, 315.0f - (rows - 1) * CARD_SPACING - 101.0f, 0);
}

bool PlayerEvolutionUI::Start()
{
	m_player = FindGO<Player>("player");
	BolvUI::Center(m_titleFontRender, ControllerInput::IsCurrent() ? L"進化（A）" : L"進化", -777.0f, 420.0f, 0.65f);
	for (int i = 0; i < MAX_OPTION_COUNT; ++i)
	{
		const Vector3 center = OptionCenter(i);
		BolvUI::Rect(m_cardBackground[i], CARD_SIZE, CARD_SIZE, center.x, center.y, Vector4(.30f, .32f, .33f, 1));
		BolvUI::Rect(m_cardFill[i], CARD_SIZE - 10, CARD_SIZE - 10, center.x, center.y, CARD_COLORS[i]);
		BolvUI::Rect(m_cardShade[i], CARD_SIZE - 10, 46, center.x, center.y - 42, Vector4(0, 0, 0, .16f));
	}
	for (int i = 0; i < PREVIEW_COUNT; ++i)
		m_tankPreview[i].Init(PREVIEW_FILES[i], 104, 104);
	BolvUI::Rect(m_ignoreBorder, 126, 40, -777, 0, Vector4(.30f, .32f, .33f, 1));
	BolvUI::Rect(m_ignoreFill, 116, 30, -777, 0, Vector4(.68f, .69f, .70f, 1));
	return true;
}

bool PlayerEvolutionUI::CanAcceptInput() const
{
	const auto* game = FindGO<Game>("game");
	return m_player && !m_player->GetHealth().IsDead() && game && game->IsReady() && !game->IsPaused() &&
	       GetForegroundWindow() == g_hWnd;
}

void PlayerEvolutionUI::Update()
{
	const bool pressed = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
	m_controllerConsumedSelection = false;
	if (!CanAcceptInput())
	{
		m_optionCount = 0;
		m_leftMousePressed = pressed;
		return;
	}
	auto& evolution = m_player->GetEvolutionMutable();
	const bool controller = ControllerInput::IsCurrent();
	if (!controller)
		m_controllerFocused = false;

	const bool toggled = controller && ControllerInput::Pressed(XINPUT_GAMEPAD_Y) &&
	                     (evolution.HasAvailableEvolution() || evolution.IsEvolutionSkipped());
	if (toggled)
	{
		m_controllerFocused = !m_controllerFocused;
		m_controllerConsumedSelection = true;
		if (m_controllerFocused && evolution.IsEvolutionSkipped())
			evolution.ResumeEvolution();
	}
	if (!controller && evolution.IsEvolutionSkipped() && IsMouseOverRecallArea())
		evolution.ResumeEvolution();
	if (!evolution.HasAvailableEvolution())
	{
		m_controllerFocused = false;
		m_optionCount = 0;
		m_leftMousePressed = pressed;
		return;
	}
	const int previousCount = m_optionCount;
	m_optionCount = m_player->GetEvolution().GetAvailableEvolutionCount();
	if (m_optionCount > MAX_OPTION_COUNT)
		m_optionCount = MAX_OPTION_COUNT;
	if (previousCount != m_optionCount || m_selectedCard >= m_optionCount)
		m_selectedCard = 0;

	if (m_controllerFocused && !toggled)
	{
		int next = m_selectedCard;
		if (ControllerInput::Pressed(XINPUT_GAMEPAD_DPAD_LEFT))
			--next;
		if (ControllerInput::Pressed(XINPUT_GAMEPAD_DPAD_RIGHT))
			++next;
		if (ControllerInput::Pressed(XINPUT_GAMEPAD_DPAD_UP))
			next -= 2;
		if (ControllerInput::Pressed(XINPUT_GAMEPAD_DPAD_DOWN))
			next += 2;
		m_selectedCard = next < 0 ? 0 : (next >= m_optionCount ? m_optionCount - 1 : next);
	}
	UpdateCards();

	if (m_controllerFocused && !toggled)
	{
		if (ControllerInput::Pressed(XINPUT_GAMEPAD_B))
			SelectCard(-1);
		else if (ControllerInput::Pressed(XINPUT_GAMEPAD_A))
			SelectCard(m_selectedCard);
	}
	else if (!controller && pressed && !m_leftMousePressed)
	{
		if (IsMouseOver(IgnoreCenter(m_optionCount), 126, 40))
			SelectCard(-1);
		else
		{
			for (int i = 0; i < m_optionCount; ++i)
			{
				if (!IsMouseOver(OptionCenter(i), CARD_SIZE, CARD_SIZE))
					continue;
				SelectCard(i);
				break;
			}
		}
	}
	m_leftMousePressed = pressed;
}

void PlayerEvolutionUI::UpdateCards()
{
	const auto& evolution = m_player->GetEvolution();
	// 候補が1枚なら、見出しもそのカードの中央へそろえる。
	BolvUI::Center(m_titleFontRender, L"進化", m_optionCount == 1 ? OptionCenter(0).x : -777.0f, 420.0f, 0.65f);
	for (int i = 0; i < m_optionCount; ++i)
	{
		const Vector3 center = OptionCenter(i);
		const auto tankClass = evolution.GetAvailableEvolution(i);
		const wchar_t* name = BolvUI::TankName(tankClass);
		// 長い日本語名もカードの内側へ収める。
		const Vector2 measured = g_graphicsEngine->GetFontEngine().MeasureText(name);
		const float scale = std::fmin(0.39f, (CARD_SIZE - 18) / std::fmax(1.0f, measured.x));
		BolvUI::Center(m_optionFontRender[i], name, center.x, center.y - 45, scale);
		const bool hover = ControllerInput::IsCurrent()
		    ? m_controllerFocused && i == m_selectedCard
		    : IsMouseOver(center, CARD_SIZE, CARD_SIZE);
		Vector4 color = (tankClass == PlayerEvolution::Necromancer || tankClass == PlayerEvolution::Battleship)
		    ? CARD_COLORS[1] : tankClass == PlayerEvolution::Factory ? CARD_COLORS[5] :
	      (tankClass == PlayerEvolution::Hybrid || tankClass == PlayerEvolution::Auto5 ||
	       tankClass == PlayerEvolution::Landmine || tankClass == PlayerEvolution::TriAngle ||
	       tankClass == PlayerEvolution::Booster) ? CARD_COLORS[0] :
	      (tankClass == PlayerEvolution::Auto3 || tankClass == PlayerEvolution::Rocketeer) ? CARD_COLORS[3] :
	      (tankClass == PlayerEvolution::AutoSmasher || tankClass == PlayerEvolution::Fighter) ? CARD_COLORS[1] :
	      (tankClass == PlayerEvolution::Spike || tankClass == PlayerEvolution::Skimmer) ? CARD_COLORS[2] : CARD_COLORS[i];
		if (hover)
		{
			color.x = std::fmin(1.0f, color.x * 1.08f);
			color.y = std::fmin(1.0f, color.y * 1.08f);
			color.z = std::fmin(1.0f, color.z * 1.08f);
		}
		m_cardFill[i].SetMulColor(color);
		m_cardBackground[i].SetMulColor(hover ? Vector4(.06f, .75f, .95f, 1) : Vector4(.30f, .32f, .33f, 1));
		const int preview = static_cast<int>(tankClass);
		if (preview >= 0 && preview < PREVIEW_COUNT)
		{
			m_tankPreview[preview].SetPosition(center + Vector3(0, 18, 0));
			m_tankPreview[preview].Update();
		}
	}
	const Vector3 ignore = IgnoreCenter(m_optionCount);
	m_ignoreBorder.SetPosition(ignore);
	m_ignoreBorder.Update();
	m_ignoreFill.SetPosition(ignore);
	m_ignoreFill.SetMulColor(IsMouseOver(ignore, 126, 40) ? Vector4(.80f, .81f, .82f, 1)
	                                                      : Vector4(.68f, .69f, .70f, 1));
	m_ignoreFill.Update();
	const wchar_t* ignoreLabel = L"無視する";
	if (ControllerInput::IsCurrent())
		ignoreLabel = m_controllerFocused ? L"B：無視する" : L"Y：進化を選択";
	BolvUI::Center(m_ignoreFontRender, ignoreLabel, ignore.x, ignore.y, .38f);
}

void PlayerEvolutionUI::SelectCard(int index)
{
	if (m_controllerFocused)
	{
		m_controllerConsumedSelection = true;
		m_controllerFocused = false;
	}
	auto& evolution = m_player->GetEvolutionMutable();
	if (index < 0)
		evolution.SkipEvolution();
	else if (!evolution.EvolveTo(evolution.GetAvailableEvolution(index)))
		return;

	if (auto* audio = FindGO<AudioManager>("audioManager"))
	{
		audio->PlaySelectSE();
		if (index >= 0)
			audio->PlayEvolveSE(true);
	}
	m_player->ResetInputAfterPause();
	m_optionCount = 0;
}

void PlayerEvolutionUI::Render(RenderContext& rc)
{
	if (!m_player || m_player->GetHealth().IsDead() || !m_player->GetEvolution().HasAvailableEvolution() ||
	    !m_optionCount)
		return;
	m_titleFontRender.Draw(rc);
	for (int i = 0; i < m_optionCount; ++i)
	{
		m_cardBackground[i].Draw(rc);
		m_cardFill[i].Draw(rc);
		m_cardShade[i].Draw(rc);
		const int preview = static_cast<int>(m_player->GetEvolution().GetAvailableEvolution(i));
		if (preview >= 0 && preview < PREVIEW_COUNT)
			m_tankPreview[preview].Draw(rc);
		m_optionFontRender[i].Draw(rc);
	}
	m_ignoreBorder.Draw(rc);
	m_ignoreFill.Draw(rc);
	m_ignoreFontRender.Draw(rc);
}

bool PlayerEvolutionUI::IsMouseOver(const Vector3& center, float width, float height) const
{
	POINT mouse;
	RECT client;
	if (!GetCursorPos(&mouse) || !ScreenToClient(g_hWnd, &mouse) || !GetClientRect(g_hWnd, &client) ||
	    client.right <= client.left || client.bottom <= client.top)
		return false;
	const float x = mouse.x * static_cast<float>(UI_SPACE_WIDTH) / (client.right - client.left) - UI_SPACE_WIDTH * .5f;
	const float y =
	    UI_SPACE_HEIGHT * .5f - mouse.y * static_cast<float>(UI_SPACE_HEIGHT) / (client.bottom - client.top);
	return std::fabs(x - center.x) <= width * .5f && std::fabs(y - center.y) <= height * .5f;
}

bool PlayerEvolutionUI::IsMouseOverRecallArea() const
{
	// 通常の照準移動では開かず、右クリック長押しのカーソル操作中だけ開く。
	return g_isCursorVisible && IsMouseOver(Vector3(-880, 450, 0), 160, 180);
}

bool PlayerEvolutionUI::IsMouseOverControls() const
{
	if (!CanAcceptInput())
		return false;
	if (m_player->GetEvolution().IsEvolutionSkipped())
		return IsMouseOverRecallArea();
	if (!m_player->GetEvolution().HasAvailableEvolution())
		return false;
	// Updateの実行順に依存しないよう、進化管理から最新の候補数を取得する。
	int count = m_player->GetEvolution().GetAvailableEvolutionCount();
	if (count > MAX_OPTION_COUNT)
		count = MAX_OPTION_COUNT;
	for (int i = 0; i < count; ++i)
		if (IsMouseOver(OptionCenter(i), CARD_SIZE, CARD_SIZE))
			return true;
	const Vector3 ignore = IgnoreCenter(count);
	return count > 0 && IsMouseOver(ignore, 126, 40);
}

bool PlayerEvolutionUI::ControllerHasFocus()
{
	const auto* ui = FindGO<PlayerEvolutionUI>("playerEvolutionUI");
	return ui && (ui->m_controllerFocused || ui->m_controllerConsumedSelection);
}

bool PlayerEvolutionUI::PointerBlocksShooting()
{
	const auto* ui = FindGO<PlayerEvolutionUI>("playerEvolutionUI");
	return ui && ui->IsMouseOverControls();
}
