#include "stdafx.h"
#include "TitleUI.h"
#include "AudioManager.h"
#include "system/system.h"
#include <cmath>

namespace
{
    constexpr float GRID_SPACING = 64.0f;
    constexpr float BUTTON_WIDTH = 480.0f;
    constexpr float BUTTON_HEIGHT = 82.0f;
    constexpr float BUTTON_Y[] = { 40.0f, -75.0f, -300.0f };
    bool Pressed(int key) { return (GetAsyncKeyState(key) & 0x8000) != 0; }

    void PlaceSprite(SpriteRender& sprite, float y)
    {
        // Render2D uses a fixed UI target; the engine scales the completed image.
        sprite.SetScale(Vector3(1.0f, 1.0f, 1.0f));
        sprite.SetPosition(Vector3(0.0f, y, 0.0f));
    }

    void CenterText(FontRender& font, const wchar_t* text, float scale, float y)
    {
        const Vector2 size = g_graphicsEngine->GetFontEngine().MeasureText(text);
        font.SetText(text);
        font.SetScale(scale);
        font.SetPosition(Vector3(0.0f, y, 0.0f));
        // SpriteFont uses a pixel origin; Font::Draw flips the Y origin.
        font.SetPivot(size.x * 0.5f, 1.0f - size.y * 0.5f);
        font.SetShadowParam(false, 0.0f, Vector4(0.0f, 0.0f, 0.0f, 0.0f));
    }
}

bool TitleUI::Start()
{
    g_isCursorVisible = true;
    ClipCursor(nullptr);
    while (ShowCursor(TRUE) < 0) {}
    SetCursor(LoadCursor(nullptr, IDC_ARROW));
    m_background.Init("Assets/sprite/White.dds", UI_SPACE_WIDTH, UI_SPACE_HEIGHT);
    m_background.SetMulColor(Vector4(0.78f, 0.79f, 0.80f, 1.0f));
    PlaceSprite(m_background, 0.0f);
    m_background.Update();
    for (auto& line : m_verticalGrid)
    {
        line.Init("Assets/sprite/White.dds", 1, UI_SPACE_HEIGHT);
        line.SetMulColor(Vector4(0.45f, 0.47f, 0.49f, 0.18f));
    }
    for (auto& line : m_horizontalGrid)
    {
        line.Init("Assets/sprite/White.dds", UI_SPACE_WIDTH, 1);
        line.SetMulColor(Vector4(0.45f, 0.47f, 0.49f, 0.18f));
    }
    m_logo.Init("Assets/sprite/BolvLogo.DDS", 880.0f, 880.0f * 793.0f / 1983.0f);
    PlaceSprite(m_logo, 315.0f);
    m_logo.Update();
    CenterText(m_subtitleFont, L"3D戦車シューティング", 0.8f, 180.0f);
    m_subtitleFont.SetColor(Vector4(0.20f, 0.28f, 0.34f, 1.0f));
    const wchar_t* labels[] = {
        L"ゲームスタート",
        L"戦車図鑑",
        L"ゲーム終了"
    };
    for (int i = 0; i < 3; ++i)
    {
        m_buttonBorders[i].Init("Assets/sprite/White.dds", BUTTON_WIDTH + 4.0f, BUTTON_HEIGHT + 4.0f);
        PlaceSprite(m_buttonBorders[i], BUTTON_Y[i]);
        m_buttonBorders[i].Update();
        m_buttonFills[i].Init("Assets/sprite/White.dds", BUTTON_WIDTH, BUTTON_HEIGHT);
        PlaceSprite(m_buttonFills[i], BUTTON_Y[i]);
        m_buttonFills[i].Update();
        CenterText(m_buttonLabels[i], labels[i], 1.0f, BUTTON_Y[i] + (i == 1 ? 12.0f : 0.0f));
    }
    CenterText(m_comingSoonFont, L"準備中", 0.55f, BUTTON_Y[1] - 22.0f);
    m_comingSoonFont.SetColor(Vector4(0.36f, 0.44f, 0.52f, 1.0f));
    CenterText(m_hintFont, L"WASD・上下キー・Tab：選択　Enter／Space：決定　左クリックでも操作可能", 0.55f, -465.0f);
    m_hintFont.SetColor(Vector4(0.22f, 0.28f, 0.34f, 1.0f));
    GetCursorPos(&m_lastMouse);
    m_wasMousePressed = Pressed(VK_LBUTTON);
    m_wasEnterPressed = Pressed(VK_RETURN) || Pressed(VK_SPACE);
    m_navigationBlocked = Pressed(VK_UP) || Pressed('W') || Pressed('A') ||
        Pressed(VK_DOWN) || Pressed(VK_TAB) || Pressed('S') || Pressed('D');
    for (auto& brick : m_bricks) { brick.Init("Assets/sprite/White.dds", 124, 94); }
    for (int i = 0; i < 9; ++i)
    {
        const float y = (i - 4) * 4.0f;
        m_introBullet[i].Init("Assets/sprite/White.dds", 2.0f * std::sqrt(400.0f - y * y), 4);
        m_introBullet[i].SetMulColor(Vector4(0.08f, 0.73f, 0.93f, 1));
    }
    for (auto& dust : m_dust) { dust.Init("Assets/sprite/White.dds", 12, 12); }
    InitBackgroundBattle();
    m_settings.Start();
    UpdatePresentation(0);
    UpdateColors();
    return true;
}

int TitleUI::HitTest(float x, float y) const
{
    if (m_settings.HitGear(x, y)) { return 3; }
    if (std::fabs(x) > BUTTON_WIDTH * 0.5f) { return -1; }
    for (int i = 0; i < 3; ++i)
    {
        if (std::fabs(y - BUTTON_Y[i]) <= BUTTON_HEIGHT * 0.5f) { return i; }
    }
    return -1;
}

void TitleUI::UpdateColors()
{
    m_settings.SetGearSelected(m_selected == 3);
    for (int i = 0; i < 3; ++i)
    {
        const bool selected = i == m_selected;
        m_buttonBorders[i].SetMulColor(selected ? Vector4(0.08f, 0.73f, 0.93f, 1.0f) : Vector4(0.12f, 0.20f, 0.28f, 1.0f));
        m_buttonFills[i].SetMulColor(selected ? Vector4(0.04f, 0.20f, 0.29f, 1.0f) : Vector4(0.045f, 0.075f, 0.11f, 1.0f));
        m_buttonLabels[i].SetColor(i == 1 ? Vector4(0.39f, 0.47f, 0.55f, 1.0f) : Vector4(0.90f, 0.96f, 1.0f, 1.0f));
    }
}

void TitleUI::UpdateNavigation(bool up, bool down, bool active, float deltaTime)
{
    constexpr float INPUT_INTERVAL = 0.20f;
    constexpr float FIRST_REPEAT_DELAY = 0.40f;
    m_navigationCooldown -= deltaTime;
    if (m_navigationCooldown < 0.0f) { m_navigationCooldown = 0.0f; }
    if (!active)
    {
        m_navigationBlocked = true;
    }
    if (m_navigationBlocked)
    {
        if (active && !up && !down) { m_navigationBlocked = false; }
        m_navigationDirection = 0;
        return;
    }
    const int direction = up == down ? 0 : (up ? -1 : 1);
    if (direction == 0)
    {
        m_navigationDirection = 0;
        return;
    }
    bool navigate = false;
    if (direction != m_navigationDirection)
    {
        m_navigationDirection = direction;
        m_navigationRepeat = FIRST_REPEAT_DELAY;
        navigate = m_navigationCooldown <= 0.000001f;
    }
    else
    {
        m_navigationRepeat -= deltaTime;
        navigate = m_navigationRepeat <= 0.000001f && m_navigationCooldown <= 0.000001f;
    }
    if (navigate)
    {
        // Share the cooldown across keys and directions; never catch up in a loop.
        const int index = m_selected == 0 ? 0 : (m_selected == 2 ? 1 : 2);
        const int selectable[] = { 0, 2, 3 };
        m_selected = selectable[(index + direction + 3) % 3];
        m_navigationCooldown = INPUT_INTERVAL;
        if (m_navigationRepeat <= 0.000001f) { m_navigationRepeat = INPUT_INTERVAL; }
    }
}

void TitleUI::Update()
{
    const bool active = GetForegroundWindow() == g_hWnd;
    const bool mousePressed = Pressed(VK_LBUTTON);
    const bool enterPressed = Pressed(VK_RETURN) || Pressed(VK_SPACE);
    const bool upPressed = Pressed(VK_UP) || Pressed('W') || Pressed('A');
    const bool downPressed = Pressed(VK_DOWN) || Pressed(VK_TAB) || Pressed('S') || Pressed('D');
    UpdatePresentation(active ? g_gameTime->GetFrameDeltaTime() : 0.0f);
    if (m_presentationTime < 2.6f)
    {
        if (active && ((enterPressed && !m_wasEnterPressed) || (mousePressed && !m_wasMousePressed)))
        {
            m_presentationTime = 2.6f;
            UpdatePresentation(0);
        }
        m_wasMousePressed = mousePressed;
        m_wasEnterPressed = enterPressed;
        m_navigationBlocked = true;
        GetCursorPos(&m_lastMouse);
        return;
    }
    if (m_settings.IsOpen())
    {
        m_settings.Update();
        m_wasMousePressed = mousePressed;
        m_wasEnterPressed = enterPressed;
        m_navigationBlocked = true;
        GetCursorPos(&m_lastMouse);
        return;
    }
    POINT mouse;
    int hovered = -1;
    if (active && GetCursorPos(&mouse))
    {
        const bool moved = mouse.x != m_lastMouse.x || mouse.y != m_lastMouse.y;
        m_lastMouse = mouse;
        RECT client;
        if (ScreenToClient(g_hWnd, &mouse) && GetClientRect(g_hWnd, &client) && client.right > client.left && client.bottom > client.top)
        {
            const float x = mouse.x * static_cast<float>(UI_SPACE_WIDTH) / (client.right - client.left) - UI_SPACE_WIDTH * 0.5f;
            const float y = UI_SPACE_HEIGHT * 0.5f - mouse.y * static_cast<float>(UI_SPACE_HEIGHT) / (client.bottom - client.top);
            hovered = HitTest(x, y);
            if (moved && hovered != -1 && hovered != 1) { m_selected = hovered; }
        }
    }
    UpdateNavigation(upPressed, downPressed, active, g_gameTime->GetFrameDeltaTime());
    const bool clicked = active && mousePressed && !m_wasMousePressed && hovered != -1 && hovered != 1;
    const bool confirmed = active && enterPressed && !m_wasEnterPressed;
    if (clicked) { m_selected = hovered; }
    if (m_action == Action::None && (clicked || confirmed))
    {
        if (m_selected == 3)
        {
            m_settings.Open();
            AudioManager::PlaySelectSE();
        }
        else { m_action = m_selected == 0 ? Action::StartGame : Action::ExitGame; }
    }
    m_wasMousePressed = mousePressed;
    m_wasEnterPressed = enterPressed;
    UpdateColors();
}

TitleUI::Action TitleUI::ConsumeAction()
{
    const Action action = m_action;
    m_action = Action::None;
    return action;
}

void TitleUI::Render(RenderContext& rc)
{
    m_background.Draw(rc);
    for (auto& line : m_verticalGrid) { line.Draw(rc); }
    for (auto& line : m_horizontalGrid) { line.Draw(rc); }
    for (auto& dust : m_dust) { dust.Draw(rc); }
    DrawBackgroundBattle(rc);
    if (m_presentationTime < 0.70f) { DrawPresentation(rc); return; }
    for (int i = 0; i < 3; ++i)
    {
        m_buttonBorders[i].Draw(rc);
        m_buttonFills[i].Draw(rc);
    }
    m_logo.Draw(rc);
    m_subtitleFont.Draw(rc);
    for (auto& label : m_buttonLabels) { label.Draw(rc); }
    m_comingSoonFont.Draw(rc);
    m_hintFont.Draw(rc);
    DrawPresentation(rc);
    if (m_presentationTime >= 2.6f) { m_settings.Render(rc); }
}

void TitleUI::UpdatePresentation(float deltaTime)
{
    // Use the fixed UI space, independently of monitor resolution.
    if (deltaTime < 0) { deltaTime = 0; }
    if (deltaTime > 0.05f) { deltaTime = 0.05f; }
    const float previousTime = m_presentationTime;
    m_presentationTime += deltaTime;
    const float clock = m_presentationTime;
    // 固定UI座標で格子を循環させる。1マス分で折り返すので、長時間でも端が途切れない。
    const float gridX = std::fmod(clock * 5.0f, GRID_SPACING);
    const float gridY = std::fmod(clock * 3.0f, GRID_SPACING);
    for (int i = 0; i < static_cast<int>(m_verticalGrid.size()); ++i)
    {
        m_verticalGrid[i].SetPosition(Vector3(-static_cast<float>(UI_SPACE_WIDTH) * 0.5f - GRID_SPACING + i * GRID_SPACING + gridX, 0, 0));
        m_verticalGrid[i].Update();
    }
    for (int i = 0; i < static_cast<int>(m_horizontalGrid.size()); ++i)
    {
        m_horizontalGrid[i].SetPosition(Vector3(0, -static_cast<float>(UI_SPACE_HEIGHT) * 0.5f - GRID_SPACING + i * GRID_SPACING + gridY, 0));
        m_horizontalGrid[i].Update();
    }
    // Trigger each cue only when its visual event is crossed; skipping omits intro cues.
    if (previousTime < 0.05f && clock >= 0.05f && clock < 0.70f)
    {
        AudioManager::PlayTitleFlybySE();
    }
    if (previousTime < 0.70f && clock >= 0.70f && clock < 2.6f)
    {
        AudioManager::PlayTitleBricksSE();
    }
    if (clock >= 2.6f && !m_titleBGMStarted)
    {
        if (auto* audio = FindGO<AudioManager>("titleAudioManager"))
        {
            audio->PlayTitleBGM();
            m_titleBGMStarted = true;
        }
    }
    m_logo.SetPosition(Vector3(0, 315 + std::sin(clock * 1.2f) * 4, 0));
    m_logo.Update();
    for (int i = 0; i < 24; ++i)
    {
        const float x = std::fmod(i * 137.0f + clock * (8 + i % 5), 2040.0f) - 1020;
        const float y = std::fmod(i * 193.0f + clock * (12 + i % 7), 1200.0f) - 600;
        const float alpha = std::fabs(x) < 490 ? 0.04f : 0.12f;
        m_dust[i].SetPosition(Vector3(x, y, 0));
        m_dust[i].SetMulColor(Vector4(0.15f, 0.42f, 0.52f, alpha));
        m_dust[i].Update();
    }
    UpdateBackgroundBattle();
    if (clock >= 2.6f) { return; }
    for (int i = 0; i < BRICK_COUNT; ++i)
    {
        const int row = i / 17;
        const float x = (i % 17 - 8) * 128.0f + (row % 2) * 64.0f;
        const float y = 550.0f - row * 98.0f;
        const float distance = std::sqrt(x * x + y * y);
        const float delay = 0.70f + distance / 2600.0f;
        const float age = clock > delay ? clock - delay : 0.0f;
        const float direction = x < 0 ? -1.0f : 1.0f;
        const float vx = x * 1.4f + direction * (80 + i % 5 * 25);
        const float vy = y * 1.1f + 140 + i % 7 * 25;
        m_bricks[i].SetPosition(Vector3(x + vx * age, y + vy * age - 700 * age * age, 0));
        const float shrink = 1.0f / (1.0f + age * 0.7f);
        m_bricks[i].SetScale(Vector3(shrink, shrink, 1));
        float alpha = 1.0f - age / 1.2f;
        if (alpha < 0) { alpha = 0; }
        const float shade = (i * 17 % 9) * 0.012f;
        m_bricks[i].SetMulColor(Vector4(0.28f + shade, 0.16f + shade, 0.12f + shade, alpha));
        m_bricks[i].Update();
    }
    const float flight = clock / 0.70f;
    for (int i = 0; i < 9; ++i)
    {
        m_introBullet[i].SetPosition(Vector3(-1080 + flight * 1080, (i - 4) * 4.0f, 0));
        m_introBullet[i].Update();
    }
}

void TitleUI::DrawPresentation(RenderContext& rc)
{
    if (m_presentationTime >= 2.6f) { return; }
    for (auto& brick : m_bricks) { brick.Draw(rc); }
    if (m_presentationTime < 0.70f)
    {
        for (auto& slice : m_introBullet) { slice.Draw(rc); }
    }
}
// タイトルだけの小さな戦闘演出。実ゲームの敵・スコア・音声には触れない。
void TitleUI::InitBackgroundBattle()
{
    for (auto& tank : m_backgroundTanks)
    {
        tank.outline.Init("Assets/sprite/TitleCircle.dds", 64, 64);
        tank.body.Init("Assets/sprite/TitleCircle.dds", 56, 56);
        tank.barrelOutline.Init("Assets/sprite/White.dds", 46, 22);
        tank.barrel.Init("Assets/sprite/White.dds", 42, 16);
        tank.healthBack.Init("Assets/sprite/White.dds", 66, 7);
        tank.health.Init("Assets/sprite/White.dds", 60, 3);
    }
    for (auto& shape : m_backgroundShapes) { shape.Init("Assets/sprite/White.dds", 30, 30); }
    for (auto& shot : m_backgroundShots) { shot.sprite.Init("Assets/sprite/TitleCircle.dds", 17, 17); }
    for (auto& spark : m_backgroundSparks) { spark.Init("Assets/sprite/White.dds", 7, 7); }
    m_backgroundImpactAges.fill(-1);
}

void TitleUI::UpdateBackgroundBattle()
{
    constexpr float ARRIVAL_START = 6.0f;
    constexpr float DUEL_START = 9.0f;
    constexpr float RECOVERY_DURATION = 5.0f;
    constexpr float MAX_HP = 5.0f;
    constexpr float SHOT_INTERVAL = 0.8f;
    constexpr float SHOT_SPEED = 430.0f;
    const float elapsed = m_presentationTime > 2.6f ? m_presentationTime - 2.6f : 0;
    const float deltaTime = elapsed - m_backgroundLastTime;
    m_backgroundLastTime = elapsed;
    m_backgroundPhaseTime += deltaTime;
    if (m_backgroundDefeatAge >= 0) { m_backgroundDefeatAge += deltaTime; }
    // 登場だけを時間制御する。戦闘は着弾でHPが0になるまで続ける。
    if (m_backgroundBattlePhase == 0 && m_backgroundPhaseTime >= DUEL_START)
    {
        m_backgroundBattlePhase = 1;
        m_backgroundPhaseTime = 0;
        for (auto& shot : m_backgroundShots) { shot.age = -1; }
        m_backgroundShotTimers = { 0, 0.3f };
    }
    else if (m_backgroundBattlePhase == 2 && m_backgroundPhaseTime >= RECOVERY_DURATION)
    {
        m_backgroundSurvivor = 1 - m_backgroundDefeated;
        m_backgroundTankHP[m_backgroundDefeated] = MAX_HP;
        m_backgroundDefeated = -1;
        m_backgroundBattlePhase = 0;
        m_backgroundPhaseTime = 0;
    }
    const float time = m_backgroundPhaseTime;
    const int resident = m_backgroundSurvivor;
    const int challenger = 1 - resident;
    const bool duel = m_backgroundBattlePhase == 1;
    const Vector4 colors[] = { Vector4(0.03f,0.65f,0.85f,0.90f), Vector4(0.92f,0.25f,0.30f,0.90f) };
    const Vector3 shapes[] = { Vector3(-790,180,0), Vector3(-580,-260,0), Vector3(780,160,0), Vector3(590,-250,0) };
    Vector3 positions[2];
    float visibility[2];
    for (int i = 0; i < 2; ++i)
    {
        const float side = i == 0 ? -1.0f : 1.0f;
        const float arrival = m_backgroundBattlePhase != 0 ? 1 : (time < ARRIVAL_START ? 0 : (time - ARRIVAL_START) / (DUEL_START - ARRIVAL_START));
        const float approach = i == challenger ? (1 - arrival) * 450 : 0;
        positions[i] = Vector3(side * (640 + approach) + std::sin(elapsed * 0.2f + i * 2) * 20,
            -20 + std::sin(elapsed * 0.18f + i * 2) * 30, 0);
        visibility[i] = m_backgroundBattlePhase == 0 && i == challenger && time < ARRIVAL_START ? 0.0f : 1.0f;
        if (m_backgroundTankHP[i] <= 0) { visibility[i] = 0; }
        if (m_backgroundHitFlash[i] > 0) { m_backgroundHitFlash[i] -= deltaTime; }
        if (!duel && m_backgroundTankHP[i] > 0 && m_backgroundTankHP[i] < MAX_HP)
        {
            m_backgroundTankHP[i] += deltaTime * 0.4f;
            if (m_backgroundTankHP[i] > MAX_HP) { m_backgroundTankHP[i] = MAX_HP; }
        }
    }
    for (int i = 0; i < 4; ++i)
    {
        if (m_backgroundShapeHP[i] == 0)
        {
            m_backgroundShapeRespawn[i] -= deltaTime;
            if (m_backgroundShapeRespawn[i] <= 0) { m_backgroundShapeHP[i] = 2; }
        }
    }
    for (int i = 0; i < 2; ++i)
    {
        auto& tank = m_backgroundTanks[i];
        const bool farming = !duel && (m_backgroundBattlePhase == 0 ? i == resident : i == 1 - m_backgroundDefeated);
        int& shapeIndex = m_backgroundTargets[i];
        // 時刻で照準を往復させず、今の図形が壊れたときだけ次の図形へ移る。
        if (m_backgroundShapeHP[shapeIndex] == 0 && m_backgroundShapeHP[i * 2 + (1 - shapeIndex % 2)] > 0)
        {
            shapeIndex = i * 2 + (1 - shapeIndex % 2);
        }
        const Vector3 target = farming ? shapes[shapeIndex] : positions[1-i];
        Vector3 direction = target - positions[i]; direction.Normalize();
        m_backgroundShotTimers[i] -= deltaTime;
        const bool firing = visibility[i] > 0 && (duel || (farming && m_backgroundShapeHP[shapeIndex] > 0));
        if (firing && m_backgroundShotTimers[i] <= 0)
        {
            for (int slot = i * 6; slot < i * 6 + 6; ++slot)
            {
                auto& shot = m_backgroundShots[slot];
                if (shot.age >= 0) { continue; }
                // 発射時の方向を保存するので、砲身が次の図形へ向いても弾は曲がらない。
                shot.position = positions[i] + direction * 54;
                shot.direction = direction;
                shot.owner = i;
                shot.targetShape = farming ? shapeIndex : -1;
                shot.age = 0;
                m_backgroundShotTimers[i] = SHOT_INTERVAL;
                break;
            }
        }
        const float recoil = firing && m_backgroundShotTimers[i] > SHOT_INTERVAL - 0.12f ? 3.0f : 0.0f;
        const Vector3 center = positions[i] - direction * recoil;
        Quaternion rotation = Quaternion::Identity;
        rotation.SetRotationDeg(Vector3::AxisZ, std::atan2(direction.y,direction.x) * 180.0f / 3.14159265f);
        const Vector3 barrel = center + direction * 30;
        Vector4 color = m_backgroundHitFlash[i] > 0 ? Vector4(1,1,1,0.95f) : colors[i]; color.w *= visibility[i];
        const Vector4 outline(0.24f,0.28f,0.31f,0.90f * visibility[i]);
        tank.barrelOutline.SetPosition(barrel); tank.barrelOutline.SetRotation(rotation);
        tank.barrelOutline.SetMulColor(outline); tank.barrelOutline.Update();
        tank.barrel.SetPosition(barrel); tank.barrel.SetRotation(rotation);
        tank.barrel.SetMulColor(Vector4(0.50f,0.54f,0.56f,0.90f * visibility[i])); tank.barrel.Update();
        tank.outline.SetPosition(center); tank.outline.SetMulColor(outline); tank.outline.Update();
        tank.body.SetPosition(center); tank.body.SetMulColor(color); tank.body.Update();
        const float hp = m_backgroundTankHP[i] / MAX_HP;
        tank.healthBack.SetPosition(center + Vector3(0,-43,0));
        tank.healthBack.SetMulColor(outline); tank.healthBack.Update();
        tank.health.SetPosition(center + Vector3(-30 * (1-hp),-43,0));
        tank.health.SetScale(Vector3(hp,1,1));
        tank.health.SetMulColor(Vector4(0.15f,0.75f,0.30f,0.8f * visibility[i])); tank.health.Update();
    }
    for (int index = 0; index < static_cast<int>(m_backgroundShots.size()); ++index)
    {
        auto& shot = m_backgroundShots[index];
        if (m_backgroundImpactAges[index] >= 0) { m_backgroundImpactAges[index] += deltaTime; }
        if (shot.age >= 0)
        {
            const Vector3 previous = shot.position;
            shot.position += shot.direction * (SHOT_SPEED * deltaTime);
            shot.age += deltaTime;
            const Vector3 target = shot.targetShape >= 0 ? shapes[shot.targetShape] : positions[1-shot.owner];
            // 線分と円の判定で、フレームをまたいだ着弾の通り抜けを防ぐ。
            const Vector3 movement = shot.position - previous;
            const float lengthSquared = movement.LengthSq();
            float ratio = lengthSquared > 0 ? (target - previous).Dot(movement) / lengthSquared : 0;
            if (ratio < 0) { ratio = 0; }
            if (ratio > 1) { ratio = 1; }
            const bool targetAlive = shot.targetShape >= 0 ? m_backgroundShapeHP[shot.targetShape] > 0
                : m_backgroundBattlePhase == 1 && m_backgroundTankHP[1-shot.owner] > 0;
            const float hitRadius = shot.targetShape >= 0 ? 30.0f : 37.0f;
            if (targetAlive && (target - (previous + movement * ratio)).LengthSq() < hitRadius * hitRadius)
            {
                m_backgroundImpactAges[index] = 0;
                m_backgroundImpactPositions[index] = target;
                if (shot.targetShape >= 0 && --m_backgroundShapeHP[shot.targetShape] == 0)
                {
                    m_backgroundShapeRespawn[shot.targetShape] = 5;
                }
                if (shot.targetShape < 0)
                {
                    const int victim = 1 - shot.owner;
                    m_backgroundTankHP[victim] -= 1;
                    m_backgroundHitFlash[victim] = 0.12f;
                    if (m_backgroundTankHP[victim] <= 0)
                    {
                        m_backgroundTankHP[victim] = 0;
                        m_backgroundDefeated = victim;
                        m_backgroundDefeatPosition = target;
                        m_backgroundDefeatAge = 0;
                        m_backgroundBattlePhase = 2;
                        m_backgroundPhaseTime = 0;
                        // 勝敗確定後の残弾で、勝者まで倒れないように片付ける。
                        for (auto& remaining : m_backgroundShots) { remaining.age = -1; }
                    }
                }
                shot.age = -1;
            }
            else if (shot.age > 4) { shot.age = -1; }
        }
        shot.sprite.SetPosition(shot.position);
        Vector4 color = colors[shot.owner]; color.w = shot.age >= 0 ? 0.75f : 0;
        shot.sprite.SetMulColor(color); shot.sprite.Update();
        for (int fragment = 0; fragment < 3; ++fragment)
        {
            const float age = m_backgroundImpactAges[index];
            auto& spark = m_backgroundSparks[index * 3 + fragment];
            const float angle = fragment * 2.0944f + index;
            spark.SetPosition(m_backgroundImpactPositions[index] + Vector3(std::cos(angle),std::sin(angle),0) * (age * 70));
            spark.SetMulColor(Vector4(0.90f,0.60f,0.18f,age >= 0 && age < 0.3f ? (1-age/0.3f)*0.6f : 0));
            spark.Update();
        }
    }
    for (int i = 0; i < 4; ++i)
    {
        const float size = m_backgroundShapeHP[i] > 0 ? 1.0f : 0;
        m_backgroundShapes[i].SetPosition(shapes[i]);
        m_backgroundShapes[i].SetScale(Vector3(size,size,1));
        Quaternion rotation = Quaternion::Identity;
        rotation.SetRotationDeg(Vector3::AxisZ, elapsed * (i % 2 ? -10 : 8) + i * 35);
        m_backgroundShapes[i].SetRotation(rotation);
        m_backgroundShapes[i].SetMulColor(Vector4(0.95f,0.75f,0.17f,0.55f));
        m_backgroundShapes[i].Update();
    }
    const float defeatAge = m_backgroundDefeatAge;
    for (int i = 0; i < 12; ++i)
    {
        const float angle = i * 6.2831853f / 12;
        auto& spark = m_backgroundSparks[36+i];
        spark.SetPosition(m_backgroundDefeatPosition + Vector3(std::cos(angle),std::sin(angle),0) * (defeatAge * 110));
        Vector4 color = colors[m_backgroundDefeated >= 0 ? m_backgroundDefeated : 0];
        color.w = defeatAge >= 0 && defeatAge < 0.9f ? (1 - defeatAge / 0.9f) * 0.75f : 0;
        spark.SetMulColor(color); spark.Update();
    }
}

void TitleUI::DrawBackgroundBattle(RenderContext& rc)
{
    if (m_presentationTime < 2.6f) { return; }
    for (auto& shape : m_backgroundShapes) { shape.Draw(rc); }
    for (auto& shot : m_backgroundShots) { shot.sprite.Draw(rc); }
    for (auto& tank : m_backgroundTanks)
    {
        tank.barrelOutline.Draw(rc); tank.barrel.Draw(rc);
        tank.outline.Draw(rc); tank.body.Draw(rc);
        tank.healthBack.Draw(rc); tank.health.Draw(rc);
    }
    for (auto& spark : m_backgroundSparks) { spark.Draw(rc); }
}
