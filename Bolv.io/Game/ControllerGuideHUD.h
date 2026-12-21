#pragma once

class ControllerGuideHUD
{
public:
	void Init();
	void Render(RenderContext& rc);

private:
	static constexpr int GUIDE_COUNT = 6;
	SpriteRender m_icons[GUIDE_COUNT];
	SpriteRender m_menuLines[3];
	FontRender m_glyphs[GUIDE_COUNT];
	FontRender m_labels[GUIDE_COUNT];
};
