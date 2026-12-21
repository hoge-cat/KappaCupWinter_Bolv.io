#pragma once

class ControllerGuideHUD
{
public:
	void Init();
	void Render(RenderContext& rc);

private:
	static constexpr int GUIDE_COUNT = 7;
	struct Prompt
	{
		SpriteRender background;
		FontRender glyph;
		FontRender label;
	};
	Prompt m_controller[GUIDE_COUNT];
	Prompt m_keyboard[GUIDE_COUNT];
	SpriteRender m_stickStems[2], m_stickCaps[2];
	SpriteRender m_menuLines[3];
	SpriteRender m_directionKeys[4];
	FontRender m_directionGlyphs[4];
};
