#pragma once

class ScoreGainHUD
{
public:
	void Reset(int score);
	void Update(int score, float deltaTime);
	void Render(RenderContext& rc);

private:
	FontRender m_scoreFont;
	FontRender m_gainFont;
	int m_displayedScore = 0;
	int m_targetScore = 0;
	float m_elapsed = 0.0f;
};
