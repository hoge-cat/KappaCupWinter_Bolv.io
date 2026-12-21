#include "stdafx.h"
#include "ControllerGuideHUD.h"
#include "InGameUI.h"

namespace
{
	constexpr int menuRow = 3;
}

void ControllerGuideHUD::Init()
{
	struct GuideEntry
	{
		const wchar_t* glyph;
		const wchar_t* label;
		bool round;
		Vector4 color;
	};
	const GuideEntry entries[] = {
	    {L"L", L"移動", true, Vector4(0.27f, 0.35f, 0.43f, 1)},
	    {L"R", L"視点", true, Vector4(0.27f, 0.35f, 0.43f, 1)},
	    {L"RT", L"射撃", false, Vector4(0.27f, 0.35f, 0.43f, 1)},
	    {nullptr, L"ポーズ", true, Vector4(0.27f, 0.35f, 0.43f, 1)},
	    {L"＋", L"選択", true, Vector4(0.27f, 0.35f, 0.43f, 1)},
	    {L"A", L"決定", true, Vector4(0.15f, 0.62f, 0.26f, 1)},
	};
	constexpr float iconX = 771.0f;
	constexpr float labelX = 849.0f;
	for (int i = 0; i < GUIDE_COUNT; ++i)
	{
		const auto& entry = entries[i];
		const float y = -66.0f - 40.0f * i;
		if (entry.round)
		{
			m_icons[i].Init("Assets/sprite/TitleCircle.dds", 30, 30);
			m_icons[i].SetPosition(Vector3(iconX, y, 0));
			m_icons[i].SetMulColor(entry.color);
			m_icons[i].Update();
		}
		else
		{
			BolvUI::Rect(m_icons[i], 40, 26, iconX, y, entry.color);
		}
		if (entry.glyph)
			BolvUI::Center(m_glyphs[i], entry.glyph, iconX, y, 0.45f);
		else
		{
			for (int line = 0; line < 3; ++line)
				BolvUI::Rect(m_menuLines[line], 13, 2, iconX, y + (line - 1) * 4.0f, Vector4(1, 1, 1, 1));
		}
		BolvUI::Center(m_labels[i], entry.label, labelX, y, 0.53f);
	}
}

void ControllerGuideHUD::Render(RenderContext& rc)
{
	for (int i = 0; i < GUIDE_COUNT; ++i)
	{
		m_icons[i].Draw(rc);
		if (i != menuRow)
			m_glyphs[i].Draw(rc);
		m_labels[i].Draw(rc);
	}
	for (auto& line : m_menuLines)
		line.Draw(rc);
}
