#pragma once
#include <array>
#include "MuzzleSmoke.h"

class Player;

// 出現から撃破までを管理する。通常敵の進化・ビルド処理には依存しない。
class DefenderBoss : public IGameObject
{
public:
    bool Start();
    void Update();
    void Render(RenderContext& rc);
    bool IsFighting() const { return m_state == State::Fighting; }
    const Vector3& GetPosition() const { return m_position; }
    bool HasEncounterStarted() const { return m_state != State::Waiting; }
    bool IsClearReady() const { return m_state == State::Defeated && m_defeatTimer <= 0; }
    static bool HitByProjectile(const Vector3& start, const Vector3& end,
        float radius, float damage, float& penetration);
private:
    enum class State { Waiting, Warning, Fighting, Defeated };
    void BeginWarning(const Player& player);
    void UpdateFight(Player& player, float deltaTime);
    void UpdateModels();
    void UpdateShapeContact(float deltaTime);
    void Fire(const Vector3& position, const Vector3& direction, bool trap);
    void TakeDamage(float damage);
    bool IsHit(const Vector3& start, const Vector3& end, float radius) const;
    static constexpr int MAX_HP = 1000;
    State m_state = State::Waiting;
    Vector3 m_position = Vector3::Zero;
    Vector3 m_velocity = Vector3::Zero;
    std::array<float, 3> m_recoil = {};
    MuzzleSmoke m_muzzleSmoke;
    float m_rotation = 0, m_warningTimer = 0, m_trapTimer = 1;
    float m_contactTimer = 0, m_defeatTimer = 0, m_flash = 0, m_regeneration = 0;
    // 弾の倍率による小数ダメージを、表示値への丸めと分離して保持する。
    double m_hp = MAX_HP;
    std::array<float, 3> m_shotTimers = { 0, 0.22f, 0.44f };
    std::array<Vector3, 3> m_turretPositions;
    ModelRender m_body;
    std::array<ModelRender, 3> m_turrets, m_turretBarrels, m_launchers;
    ModelRender m_bullets, m_traps;
    std::array<int, 2> m_previousProjectileCounts = {};
    SpriteRender m_barBackground, m_barFill, m_warningPanel;
    FontRender m_name, m_warning, m_warningHint;
};
