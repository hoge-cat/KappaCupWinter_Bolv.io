#pragma once


class Enemy;


class EnemyBullet : public IGameObject
{
public:

    bool Start();

    // ボス弾も既存の相殺・被弾処理を使い、寿命・移動・図形との接触を切り替える。
    void ConfigureBossProjectile(bool trap, const Vector3& direction, bool ignoreShapes = false)
    {
        m_bossProjectile = true;
        m_bossTrap = trap;
        m_ignoreShapes = ignoreShapes;
        m_remainingTime = trap ? 8.0f : 4.0f;
        // 通常敵弾の水平移動は変えず、ボス砲塔だけ高さを含む狙い撃ちに対応する。
        m_direction = direction;
        if (m_direction.LengthSq() > 0.000001f) { m_direction.Normalize(); }
        if (trap) { m_radius = 14.0f * m_levelScale; }
    }
    void DestroyProjectile() { m_bulletHealth = 0; }
    bool IsBossProjectile() const { return m_bossProjectile; }
    bool IsBossTrap() const { return m_bossTrap; }

    void Update();

    void Render(
        RenderContext& rc
    );


    // ============================================
    // 初期化
    // ============================================

    void Init(
        const Vector3& position,
        const Vector3& direction,
        float damage,
        float speed,
        float penetration,
        float collisionDamage,
        float levelScale,
        Enemy* owner
    );


    // ============================================
    // Renderer用
    // ============================================

    const Vector3& GetPosition() const
    {
        return m_position;
    }


    float GetLevelScale() const
    {
        return m_levelScale;
    }


    // ============================================
    // 状態
    // ============================================

    bool IsDead() const
    {
        return
            m_bulletHealth <= 0;
    }


    // ============================================
    // Bullet Collision Damage
    // ============================================

    float GetCollisionDamage() const
    {
        return m_collisionDamage;
    }


    void TakeCollisionDamage(
        float damage
    )
    {
        if (damage <=
            0)
        {
            return;
        }


        m_bulletHealth -=
            damage;
    }


    // ============================================
    // Player Bulletとの衝突
    // ============================================

    bool IsHitByBullet(
        const Vector3& start,
        const Vector3& end,
        float bulletRadius
    ) const;


private:

    // ============================================
    // Playerとの衝突判定
    // ============================================

    bool IsHitPlayer(
        const Vector3& start,
        const Vector3& end,
        const Vector3& playerPosition,
        float playerRadius
    ) const;


private:

    bool m_bossProjectile = false;
    bool m_bossTrap = false;
    bool m_ignoreShapes = false;
    Vector3 m_position =
        Vector3::Zero;


    Vector3 m_direction =
        Vector3::Zero;


    // ============================================
    // 発射者
    //
    // 自分自身の弾が
    // 自分に当たるのを防ぐ。
    // ============================================

    Enemy* m_owner =
        nullptr;


    // ============================================
    // Bullet性能
    // ============================================

    float m_speed =
        300.0f;


    float m_remainingTime =
        3.0f;


    // Tank・Shapeへ与えるDamage。
    float m_damage =
        1;


    // Bullet Penetration
    //
    // 弾そのもののHPとして扱う。
    float m_bulletHealth =
        100;


    // 弾同士で衝突した時のDamage。
    float m_collisionDamage =
        100;


    // ============================================
    // サイズ
    // ============================================

    float m_levelScale =
        1.0f;


    float m_radius =
        6.0f;
};