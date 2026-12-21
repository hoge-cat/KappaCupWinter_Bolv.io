#pragma once

class ControllerGuideHUD
{
public:
	void Init();
	void Render(RenderContext& rc);

private:
	SpriteRender m_panel;
	SpriteRender m_aIcon;
	SpriteRender m_rtIcon;
	FontRender m_aGlyph;
	FontRender m_rtGlyph;
	FontRender m_selectLabel;
	FontRender m_shootLabel;
};
