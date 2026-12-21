#include "stdafx.h"
#include "ControllerGuideHUD.h"
#include "ControllerInput.h"
#include "InGameUI.h"

namespace
{
	enum GuideRow { Move, Aim, Shoot, Secondary, Pause, DirectionSelection, Confirm };
	constexpr float iconX = 768.0f;
	constexpr float labelX = 871.0f;
	float RowY(int row) { return -48.0f - 36.0f * row; }

	void Circle(SpriteRender& sprite, float size, float x, float y, const Vector4& color)
	{
		sprite.Init("Assets/sprite/TitleCircle.dds", size, size);
		sprite.SetPosition(Vector3(x, y, 0));
		sprite.SetMulColor(color);
		sprite.Update();
	}
}

void ControllerGuideHUD::Init()
{
	const wchar_t* labels[] = {L"移動", L"視点", L"射撃", L"セカンダリ", L"ポーズ", L"選択", L"決定"};
	const wchar_t* keys[] = {L"WASD", L"マウス", L"左クリック", L"Shift", L"Esc", L"マウス", L"左クリック"};
	const wchar_t* pad[] = {L"L", L"R", L"RT", L"LT", nullptr, nullptr, L"A"};
	const Vector4 dark(0.14f, 0.23f, 0.31f, 1);
	const Vector4 gray(0.31f, 0.41f, 0.50f, 1);
	for (int row = 0; row < GUIDE_COUNT; ++row)
	{
		const float y = RowY(row);
		auto& keyboard = m_keyboard[row];
		BolvUI::Rect(keyboard.background, 100, 26, iconX, y, dark);
		BolvUI::Center(keyboard.glyph, keys[row], iconX, y, 0.39f);
		BolvUI::Center(keyboard.label, labels[row], labelX, y, 0.49f);

		auto& controller = m_controller[row];
		BolvUI::Center(controller.label, labels[row], labelX, y, 0.49f);
		if (row == Move || row == Aim)
		{
			Circle(controller.background, 24, iconX, y - 5, dark);
			BolvUI::Rect(m_stickStems[row], 8, 12, iconX + 2, y, gray);
			Circle(m_stickCaps[row], 21, iconX + 5, y + 5, gray);
			BolvUI::Center(controller.glyph, pad[row], iconX + 5, y + 5, 0.35f);
		}
		else if (row != DirectionSelection)
		{
			if (row == Pause || row == Confirm)
				Circle(controller.background, 28, iconX, y, row == Confirm ? Vector4(0.15f, 0.62f, 0.26f, 1) : dark);
			else
				BolvUI::Rect(controller.background, 40, 25, iconX, y, gray);
			if (pad[row])
				BolvUI::Center(controller.glyph, pad[row], iconX, y, 0.44f);
		}
	}
	const Vector4 white(1, 1, 1, 1);
	for (int line = 0; line < 3; ++line)
		BolvUI::Rect(m_menuLines[line], 13, 2, iconX, RowY(Pause) + (line - 1) * 4.0f, white);

	const float offsetX[] = {0, 13, 0, -13};
	const float offsetY[] = {10, 0, -10, 0};
	const wchar_t* arrows[] = {L"^", L">", L"v", L"<"};
	for (int i = 0; i < 4; ++i)
	{
		const float x = iconX + offsetX[i];
		const float y = RowY(DirectionSelection) + offsetY[i];
		BolvUI::Rect(m_directionKeys[i], 14, 12, x, y, dark);
		BolvUI::Center(m_directionGlyphs[i], arrows[i], x, y, 0.28f);
	}
}

void ControllerGuideHUD::Render(RenderContext& rc)
{
	const bool usingController = ControllerInput::IsCurrent();
	for (int row = 0; row < GUIDE_COUNT; ++row)
	{
		auto& prompt = usingController ? m_controller[row] : m_keyboard[row];
		if (!usingController || row != DirectionSelection)
			prompt.background.Draw(rc);
		if (usingController && (row == Move || row == Aim))
		{
			m_stickStems[row].Draw(rc);
			m_stickCaps[row].Draw(rc);
		}
		if (!usingController || (row != Pause && row != DirectionSelection))
			prompt.glyph.Draw(rc);
		prompt.label.Draw(rc);
	}
	if (usingController)
	{
		for (auto& line : m_menuLines)
			line.Draw(rc);
		for (int i = 0; i < 4; ++i)
		{
			m_directionKeys[i].Draw(rc);
			m_directionGlyphs[i].Draw(rc);
		}
	}
}
