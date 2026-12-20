#include "stdafx.h"
#include "TankVisual.h"
#include "TankWeapon.h"
#include "TankStatsFormula.h"

void TankVisual::UpdateAnnihilator(const Vector3& modelPosition, const Quaternion& bodyRotation, const Quaternion& forwardRotation, const Vector3& bodyScale, const Vector3& normalBarrelScale)
{
		if (!m_annihilatorBody.GetModel().IsInited())
		{
			if (m_enemyColor)
				m_annihilatorBody.Init("Assets/modelData/tank/TankAnnihilatorBody.tkm", nullptr, 0, enModelUpAxisZ,
				                       false, 1, true, "Assets/shader/preProcess/EnemyDroneSurface.fx");
			else
				m_annihilatorBody.Init("Assets/modelData/tank/TankAnnihilatorBody.tkm");
			m_annihilatorBarrel.Init("Assets/modelData/tank/TankAnnihilatorBarrel.tkm");
		}
		m_annihilatorBody.SetPosition(modelPosition);
		m_annihilatorBody.SetRotation(bodyRotation);
		m_annihilatorBody.SetScale(bodyScale);
		m_annihilatorBody.Update();
		m_annihilatorBarrel.SetPosition(modelPosition);
		m_annihilatorBarrel.SetRotation(forwardRotation);
		m_annihilatorBarrel.SetScale(normalBarrelScale);
		m_annihilatorBarrel.Update();
}

void TankWeapon::FireAnnihilator(const Vector3& playerPosition, const Vector3& aimDirection)
{
		Fire(playerPosition, aimDirection, 0.0f, 0.0f, TankStatsFormula::ANNIHILATOR_BULLET_SIZE);
}
