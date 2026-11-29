#pragma once
#include <array>
#include "SettingsUI.h"

class TitleUI : public IGameObject
{
public:
    enum class Action { None, StartGame, ExitGame };
    bool Start();
    void Update();
    void Render(RenderContext& rc);
    Action ConsumeAction();

private:
    SettingsUI m_settings;
    void UpdatePresentation(float deltaTime);
    void DrawPresentation(RenderContext& rc);
    void InitBackgroundBattle();
    void UpdateBackgroundBattle();
    void DrawBackgroundBattle(RenderContext& rc);
    struct BackgroundTank
    {
        SpriteRender outline;
        SpriteRender body;
        SpriteRender barrelOutline;
        SpriteRender barrel;
        SpriteRender healthBack;
        SpriteRender health;
    };
    std::array<BackgroundTank, 2> m_backgroundTanks;
    std::array<SpriteRender, 4> m_backgroundShapes;
    struct BackgroundShot
    {
        SpriteRender sprite;
        Vector3 position;
        Vector3 direction;
        float age = -1;
        int owner = 0;
        int targetShape = -1;
    };
    std::array<BackgroundShot, 12> m_backgroundShots;
    std::array<int, 2> m_backgroundTargets = { 0, 2 };
    std::array<float, 2> m_backgroundShotTimers = {};
    std::array<float, 4> m_backgroundShapeRespawn = {};
    std::array<int, 4> m_backgroundShapeHP = { 2, 2, 2, 2 };
    std::array<float, 12> m_backgroundImpactAges = {};
    std::array<Vector3, 12> m_backgroundImpactPositions;
    float m_backgroundLastTime = 0;
    int m_backgroundBattlePhase = 0;
    float m_backgroundPhaseTime = 0;
    std::array<float, 2> m_backgroundTankHP = { 5, 5 };
    std::array<float, 2> m_backgroundHitFlash = {};
    int m_backgroundSurvivor = 0;
    int m_backgroundDefeated = -1;
    Vector3 m_backgroundDefeatPosition;
    float m_backgroundDefeatAge = -1;
    std::array<SpriteRender, 48> m_backgroundSparks;
    static constexpr int BRICK_COUNT = 204;
    std::array<SpriteRender, BRICK_COUNT> m_bricks;
    std::array<SpriteRender, 9> m_introBullet;
    std::array<SpriteRender, 24> m_dust;
    float m_presentationTime = 0.0f;
    bool m_titleBGMStarted = false;
    int HitTest(float x, float y) const;
    void UpdateColors();
    void UpdateNavigation(bool up, bool down, bool active, float deltaTime);
    SpriteRender m_background;
    std::array<SpriteRender, 36> m_verticalGrid;
    std::array<SpriteRender, 24> m_horizontalGrid;
    std::array<SpriteRender, 3> m_buttonBorders;
    std::array<SpriteRender, 3> m_buttonFills;
    std::array<FontRender, 3> m_buttonLabels;
    SpriteRender m_logo;
    FontRender m_subtitleFont;
    FontRender m_comingSoonFont;
    FontRender m_hintFont;
    int m_selected = 0;
    Action m_action = Action::None;
    POINT m_lastMouse = {};
    bool m_wasMousePressed = false;
    bool m_wasEnterPressed = false;
    int m_navigationDirection = 0;
    float m_navigationCooldown = 0.0f;
    float m_navigationRepeat = 0.0f;
    bool m_navigationBlocked = false;
};