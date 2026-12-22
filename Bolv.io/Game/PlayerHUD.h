#pragma once

#include "ScoreGainHUD.h"
#include "ControllerGuideHUD.h"

class Player;

/// <summary>
/// プレイヤーのHP・経験値・戦車名を表示する。
/// </summary>
class PlayerHUD : public IGameObject
{
public:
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

private:
	void UpdateObjective(float deltaTime);
	enum class Objective { LevelUp, Capture, DefeatBoss };
	Objective m_objective = Objective::LevelUp;
	Player* m_player = nullptr;
	SpriteRender m_xpOutline, m_xpTrack, m_xpFill;
	SpriteRender m_hpTrack, m_hpFill;
	SpriteRender m_hpRegenGlow, m_hpRegenShine;
	float m_regenEffectTime = 0.0f;
	SpriteRender m_scorePanel;
	SpriteRender m_mapBorder, m_mapBackground, m_mapPlayer, m_mapBoss;
	SpriteRender m_mapEnemies[32];
	FontRender m_classFont, m_scoreHeading, m_mapHeading;
	SpriteRender m_controlPanel;
	FontRender m_controlTimer, m_controlStatus;
	SpriteRender m_objectivePanel;
	FontRender m_objectiveText;
	float m_objectiveTime = -1.0f;

	// Lv / EXP。
	FontRender m_fontRender;

	// HP。
	FontRender m_hpFontRender;

	ScoreGainHUD m_scoreGain;
	ControllerGuideHUD m_controllerGuide;

	// 強化ポイント。
	FontRender m_upgradePointFontRender;
};
