#include "stdafx.h"
#include "ControllerGuideHUD.h"
#include "InGameUI.h"

void ControllerGuideHUD::Init()
{
	constexpr float iconX = 771.0f;
	constexpr float labelX = 849.0f;
	constexpr float selectY = -212.0f;
	constexpr float shootY = -252.0f;
	BolvUI::Rect(m_panel, 184, 86, 825, -232, Vector4(0.05f, 0.12f, 0.18f, 0.86f));
	m_aIcon.Init("Assets/sprite/TitleCircle.dds", 30, 30);
	m_aIcon.SetPosition(Vector3(iconX, selectY, 0));
	m_aIcon.SetMulColor(Vector4(0.15f, 0.62f, 0.26f, 1));
	m_aIcon.Update();
	BolvUI::Rect(m_rtIcon, 40, 26, iconX, shootY, Vector4(0.27f, 0.35f, 0.43f, 1));
	BolvUI::Center(m_aGlyph, L"A", iconX, selectY, 0.47f);
	BolvUI::Center(m_rtGlyph, L"RT", iconX, shootY, 0.43f);
	BolvUI::Center(m_selectLabel, L"選択", labelX, selectY, 0.53f);
	BolvUI::Center(m_shootLabel, L"射撃", labelX, shootY, 0.53f);
}

void ControllerGuideHUD::Render(RenderContext& rc)
{
	m_panel.Draw(rc);
	m_aIcon.Draw(rc);
	m_rtIcon.Draw(rc);
	m_aGlyph.Draw(rc);
	m_rtGlyph.Draw(rc);
	m_selectLabel.Draw(rc);
	m_shootLabel.Draw(rc);
}
