#include "stdafx.h"
#include "ScoreGainHUD.h"
#include "InGameUI.h"
#include <cwchar>

namespace
{
	constexpr float scoreX = 755.0f;
	constexpr float scoreY = 433.0f;
	constexpr float holdTime = 0.25f;
	constexpr float mergeTime = 0.35f;
}

void ScoreGainHUD::Reset(int score)
{
	m_displayedScore = score;
	m_targetScore = score;
	m_elapsed = 0.0f;
}

void ScoreGainHUD::Update(int score, float deltaTime)
{
	if (score < m_targetScore)
		Reset(score);

	if (m_targetScore > m_displayedScore)
	{
		m_elapsed += deltaTime;
		if (m_elapsed >= holdTime + mergeTime)
			Reset(m_targetScore);
	}

	if (m_elapsed < holdTime && score > m_targetScore)
		m_targetScore = score;

	wchar_t scoreText[64];
	swprintf_s(scoreText, L"あなた：%d", m_displayedScore);
	BolvUI::Center(m_scoreFont, scoreText, scoreX, scoreY, 0.80f);

	if (m_targetScore > m_displayedScore)
	{
		const float progress = BolvUI::Clamp01((m_elapsed - holdTime) / mergeTime);
		wchar_t gainText[32];
		swprintf_s(gainText, L"+%d", m_targetScore - m_displayedScore);
		BolvUI::Center(m_gainFont, gainText, scoreX, scoreY - 30.0f * (1.0f - progress), 0.62f);
		m_gainFont.SetColor(Vector4(1.0f, 0.84f, 0.35f, 1.0f - progress));
		m_gainFont.SetShadowParam(true, 1.0f, Vector4(0.15f, 0.15f, 0.15f, 0.9f * (1.0f - progress)));
	}
}

void ScoreGainHUD::Render(RenderContext& rc)
{
	m_scoreFont.Draw(rc);
	if (m_targetScore > m_displayedScore)
		m_gainFont.Draw(rc);
}
