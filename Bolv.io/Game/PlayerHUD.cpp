#include "stdafx.h"
#include "DefenderBoss.h"
#include "PlayerHUD.h"
#include "Player.h"
#include <cwchar>
#include <cmath>
#include "InGameUI.h"
#include "Enemy.h"
#include "Game.h"

namespace
{
	constexpr float objectiveHoldSeconds = 5.0f;
	constexpr float objectiveSlideSeconds = 0.45f;
	constexpr float objectiveEndSeconds = objectiveHoldSeconds + objectiveSlideSeconds;
}

bool PlayerHUD::Start()
{
	m_player = FindGO<Player>("player");
	if (m_player)
		m_scoreGain.Reset(m_player->GetScore());

	// Lv / EXP。
	m_fontRender.SetPosition(Vector3(-500.0f, 300.0f, 0.0f));

	m_fontRender.SetScale(1.5f);

	m_fontRender.SetColor({1.0f, 1.0f, 1.0f, 1.0f});

	// HP。
	m_hpFontRender.SetPosition(Vector3(-500.0f, 250.0f, 0.0f));

	m_hpFontRender.SetScale(1.5f);

	m_hpFontRender.SetColor({1.0f, 1.0f, 1.0f, 1.0f});

	// 強化ポイント。
	m_upgradePointFontRender.SetPosition(Vector3(-500.0f, 150.0f, 0.0f));

	m_upgradePointFontRender.SetScale(1.5f);

	m_upgradePointFontRender.SetColor({1.0f, 1.0f, 1.0f, 1.0f});

	BolvUI::Rect(m_xpOutline, 488, 34, 0, -475, Vector4(0.18f, 0.18f, 0.18f, 0.9f));
	BolvUI::Rect(m_xpTrack, 480, 26, 0, -475, Vector4(0.45f, 0.45f, 0.45f, 0.8f));
	BolvUI::Rect(m_xpFill, 480, 26, -240, -475, Vector4(0.96f, 0.78f, 0.27f, 1));
	m_xpFill.SetPivot(Vector2(0, 0.5f));
	BolvUI::Rect(m_hpTrack, 204, 12, 0, -395, Vector4(0.18f, 0.18f, 0.18f, 0.8f));
	BolvUI::Rect(m_hpFill, 196, 6, -98, -395, Vector4(0.40f, 0.83f, 0.36f, 1));
	m_hpFill.SetPivot(Vector2(0, 0.5f));
	// 高速回復中の淡い縁光と、HPの充填範囲だけを流れる光。
	BolvUI::Rect(m_hpRegenGlow, 212, 20, 0, -395, Vector4(.35f, 1.0f, .65f, .25f));
	BolvUI::Rect(m_hpRegenShine, 20, 6, 0, -395, Vector4(.85f, 1.0f, .90f, .8f));
	BolvUI::Rect(m_scorePanel, 320, 116, 755, 437, Vector4(0.25f, 0.25f, 0.25f, 0.65f));
	BolvUI::Rect(m_controlPanel, 525, 92, 0, 446, Vector4(0.05f, 0.12f, 0.18f, 0.88f));
	BolvUI::Rect(m_objectivePanel, 880, 38, 0, 510, Vector4(0.05f, 0.12f, 0.18f, 0.88f));
	BolvUI::Rect(m_mapBorder, 184, 184, 825, -410, Vector4(0.20f, 0.20f, 0.20f, 0.85f));
	BolvUI::Rect(m_mapBackground, 176, 176, 825, -410, Vector4(0.75f, 0.75f, 0.75f, 0.65f));
	BolvUI::Rect(m_mapPlayer, 8, 8, 825, -410, Vector4(0.10f, 0.72f, 0.93f, 1));
	BolvUI::Rect(m_mapBoss, 12, 12, 0, 0, Vector4(0.9f, 0.12f, 0.18f, 1));
	for (auto& dot : m_mapEnemies)
	{
		BolvUI::Rect(dot, 5, 5, 0, 0, Vector4(0.92f, 0.29f, 0.34f, 1));
	}
	BolvUI::Center(m_scoreHeading, L"戦闘スコア", 755, 475, 0.65f);
	BolvUI::Center(m_mapHeading, L"マップ", 825, -302, 0.5f);
	m_controllerGuide.Init();
	Update();

	return true;
}

void PlayerHUD::Update()
{
	if (m_player == nullptr)
	{
		return;
	}

	const PlayerProgress& progress = m_player->GetProgress();

	// Lv / EXP。
	wchar_t levelText[256];

	if (progress.GetLevel() >= 45)
	{
		swprintf_s(levelText, 256, L"レベル45　最大レベル");
	}
	else
	{
		swprintf_s(levelText, 256, L"レベル%d　経験値 %d / %d", progress.GetLevel(), progress.GetCurrentExperience(),
		           progress.GetRequiredExperience());
	}

	m_fontRender.SetText(levelText);

	// HP。
	const PlayerHealth& health = m_player->GetHealth();
	if (health.IsHyperRegenerating())
	{
		// Updateが止まるポーズ中は、演出の時間も止める。
		m_regenEffectTime = std::fmod(m_regenEffectTime + g_gameTime->GetFrameDeltaTime(), 10.0f);
	}
	else
	{
		m_regenEffectTime = 0.0f;
	}

	wchar_t hpText[256];

	swprintf_s(hpText, 256, L"耐久力 %d / %d", health.GetHP(), health.GetMaxHP());

	m_hpFontRender.SetText(hpText);

	m_scoreGain.Update(m_player->GetScore(), g_gameTime->GetFrameDeltaTime());
	UpdateObjective(g_gameTime->GetFrameDeltaTime());

	// 強化ポイント。
	wchar_t pointText[256];

	swprintf_s(pointText, 256, L"POINTS: %d", progress.GetUpgradePoints());

	m_upgradePointFontRender.SetText(pointText);
	BolvUI::Center(m_fontRender, levelText, 0, -475, 0.58f);
	BolvUI::Center(m_hpFontRender, hpText, 0, -371, 0.50f);
	const auto tankClass = m_player->GetEvolution().GetCurrentClass();
	BolvUI::Center(m_classFont, BolvUI::TankName(tankClass), 0, -435, 0.80f);
}

void PlayerHUD::Render(RenderContext& rc)
{
	if (m_player == nullptr)
	{
		return;
	}

	if (m_player->GetHealth().IsDead())
	{
		return;
	}
	const auto& progress = m_player->GetProgress();
	const auto& health = m_player->GetHealth();
	const float xp =
	    progress.GetLevel() >= 45
	        ? 1.0f
	        : BolvUI::Clamp01(static_cast<float>(progress.GetCurrentExperience()) /
	                          (progress.GetRequiredExperience() > 0 ? progress.GetRequiredExperience() : 1));
	const float hp =
	    BolvUI::Clamp01(static_cast<float>(health.GetHP()) / (health.GetMaxHP() > 0 ? health.GetMaxHP() : 1));
	m_xpOutline.Draw(rc);
	m_xpTrack.Draw(rc);
	m_xpFill.SetScale(Vector3(xp, 1, 1));
	m_xpFill.Update();
	if (xp > 0)
	{
		m_xpFill.Draw(rc);
	}
	const bool regenerating = health.IsHyperRegenerating();
	const float pulse = .5f + .5f * std::sin(m_regenEffectTime * 6.2831853f * 2.0f);
	if (regenerating)
	{
		m_hpRegenGlow.SetMulColor(Vector4(.35f, 1.0f, .65f, .15f + .20f * pulse));
		m_hpRegenGlow.Draw(rc);
	}
	m_hpFill.SetMulColor(regenerating ? Vector4(.40f + .20f * pulse, .95f, .55f, 1) : Vector4(.40f, .83f, .36f, 1));
	m_hpTrack.Draw(rc);
	m_hpFill.SetScale(Vector3(hp, 1, 1));
	m_hpFill.Update();
	if (hp > 0)
	{
		m_hpFill.Draw(rc);
		if (regenerating)
		{
			// 光を現在HPの範囲で切り取り、空の部分へはみ出させない。
			const float filledWidth = 196.0f * hp;
			const float position = std::fmod(m_regenEffectTime, 1.0f) * (filledWidth + 20.0f);
			const float left = std::fmax(0.0f, position - 20.0f);
			const float right = std::fmin(filledWidth, position);
			if (right > left)
			{
				m_hpRegenShine.SetScale(Vector3((right - left) / 20.0f, 1, 1));
				m_hpRegenShine.SetPosition(Vector3(-98.0f + (left + right) * .5f, -395, 0));
				m_hpRegenShine.Update();
				m_hpRegenShine.Draw(rc);
			}
		}
	}
	m_scorePanel.Draw(rc);
	m_scoreHeading.Draw(rc);
	m_classFont.Draw(rc);
	m_mapBorder.Draw(rc);
	m_mapBackground.Draw(rc);
	m_mapHeading.Draw(rc);
	m_controllerGuide.Render(rc);
	const auto mapPosition = [](const Vector3& p)
	{
		return Vector3(825 + (BolvUI::Clamp01((p.x + 1500) / 3000) - 0.5f) * 168,
		               -410 + (BolvUI::Clamp01((p.z + 1500) / 3000) - 0.5f) * 168, 0);
	};
	int dotCount = 0;
	QueryGOs<Enemy>("enemy",
	                [&](Enemy* enemy)
	                {
		                if (enemy->IsDead())
		                {
			                return true;
		                }
		                if (dotCount >= 32)
		                {
			                return false;
		                }
		                auto& dot = m_mapEnemies[dotCount++];
		                dot.SetPosition(mapPosition(enemy->GetPosition()));
		                dot.Update();
		                dot.Draw(rc);
		                return true;
	                });
	if (const auto* boss = FindGO<DefenderBoss>("defenderBoss"))
	{
		if (boss->IsFighting())
		{
			m_mapBoss.SetPosition(mapPosition(boss->GetPosition()));
			m_mapBoss.Update();
			m_mapBoss.Draw(rc);
		}
	}
	m_mapPlayer.SetPosition(mapPosition(m_player->GetPosition()));
	m_mapPlayer.Update();
	m_mapPlayer.Draw(rc);
	m_fontRender.Draw(rc);
	m_hpFontRender.Draw(rc);
	m_scoreGain.Render(rc);
	if (m_objectiveTime < objectiveEndSeconds)
	{
		m_objectivePanel.Draw(rc);
		m_objectiveText.Draw(rc);
	}
	if (const auto* game = FindGO<Game>("game"))
	{
		if (!game->IsPentagonControlActive())
			return;
		const auto& control = game->GetPentagonControl();
		wchar_t timer[64];
		swprintf_s(timer, L"五角形密集地帯　残り %d 秒", static_cast<int>(std::ceil(control.GetRemainingTime())));
		const auto status = control.GetStatus();
		const wchar_t* label = status == PentagonControl::Status::Controlled ? L"制圧中　+100点／秒"
		    : status == PentagonControl::Status::Contested ? L"交戦中　+100点／秒" : L"中央の円内に入ると制圧開始";
		BolvUI::Center(m_controlTimer, timer, 0, 465, 0.69f);
		BolvUI::Center(m_controlStatus, label, 0, 424, 0.62f);
		m_controlPanel.Draw(rc);
		m_controlTimer.Draw(rc);
		m_controlStatus.Draw(rc);
	}
}

void PlayerHUD::UpdateObjective(float deltaTime)
{
	auto next = m_objective;
	const auto* game = FindGO<Game>("game");
	const auto* boss = FindGO<DefenderBoss>("defenderBoss");
	if (boss && boss->IsFighting())
		next = Objective::DefeatBoss;
	else if (m_objective == Objective::LevelUp && game && game->IsPentagonControlActive())
		next = Objective::Capture;

	const bool newMessage = next != m_objective || m_objectiveTime < 0.0f;
	if (newMessage)
	{
		m_objective = next;
		m_objectiveTime = 0.0f;
	}
	else
	{
		m_objectiveTime += deltaTime;
	}
	if (m_objectiveTime >= objectiveEndSeconds || (!newMessage && m_objectiveTime <= objectiveHoldSeconds))
		return;

	const wchar_t* labels[] = {
	    L"図形や敵戦車を破壊してLv45を目指そう！",
	    L"ステージ中央の五角形密集地帯を制圧してスコアを稼ごう！",
	    L"ボスを倒そう！",
	};
	const float slide = BolvUI::Clamp01((m_objectiveTime - objectiveHoldSeconds) / objectiveSlideSeconds);
	// Defenderの名前とHPバーより下に出し、スライドが重なる間も文字を手前に描く。
	const float startY = m_objective == Objective::DefeatBoss ? 409.0f : 510.0f;
	const float y = startY + (570.0f - startY) * slide * slide;
	m_objectivePanel.SetPosition(Vector3(0, y, 0));
	m_objectivePanel.Update();
	if (newMessage)
		BolvUI::Center(m_objectiveText, labels[static_cast<int>(m_objective)], 0, y, 0.61f);
	else
		m_objectiveText.SetPosition(Vector3(0, y, 0));
}
