#include "stdafx.h"
#include "PlayerHealth.h"

void PlayerHealth::TakeDamage(float damage)
{
    if (damage <= 0 || IsDead())
    {
        return;
    }

    m_hp -= damage;

    // HPがマイナスにならないようにする。
    if (m_hp < 0.0001f)
    {
        m_hp = 0;
    }
}