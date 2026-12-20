#include "stdafx.h"
#include "EnemyRenderer.h"
#include "EnemyLoadout.h"
#include "SprayerShotPattern.h"
#include "Enemy.h"

#include <cmath>

namespace
{
	const float PI = 3.14159265f;

	// Twin
	const float TWIN_BARREL_OFFSET = 11.0f;

	// 方向から砲身回転を作る
	// TankBarrelの正面は-Z。
	Quaternion CreateBarrelRotation(const Vector3& originalDirection)
	{
		Vector3 direction = originalDirection;

		direction.y = 0.0f;

		const float lengthSquared = direction.x * direction.x + direction.z * direction.z;

		if (lengthSquared <= 0.0001f)
		{
			direction = Vector3(0.0f, 0.0f, 1.0f);
		}
		else
		{
			direction.Normalize();
		}

		const Vector3 modelForward(0.0f, 0.0f, -1.0f);

		Vector3 rotationAxis;

		rotationAxis.Cross(modelForward, direction);

		const float axisLength = std::sqrt(rotationAxis.x * rotationAxis.x + rotationAxis.y * rotationAxis.y +
		                                   rotationAxis.z * rotationAxis.z);

		Quaternion rotation = Quaternion::Identity;

		if (axisLength > 0.0001f)
		{
			rotationAxis.Normalize();

			const float angle = std::atan2(axisLength, -direction.z);

			rotation.SetRotationDeg(rotationAxis, angle * 180.0f / PI);
		}
		else if (direction.z > 0.0f)
		{
			rotation.SetRotationDeg(Vector3::AxisY, 180.0f);
		}

		return rotation;
	}
} // namespace

// Start
bool EnemyRenderer::Start()
{
	// 赤い敵本体
	m_bodyRender.Init("Assets/modelData/tank/EnemyBody.tkm", nullptr, 0, EnModelUpAxis::enModelUpAxisZ, true,
	                  MAX_INSTANCE, false);

	// 通常砲身1
	m_barrelRender1.Init("Assets/modelData/tank/TankBarrel.tkm", nullptr, 0, EnModelUpAxis::enModelUpAxisZ, true,
	                     MAX_INSTANCE, false);

	// 通常砲身2
	m_barrelRender2.Init("Assets/modelData/tank/TankBarrel.tkm", nullptr, 0, EnModelUpAxis::enModelUpAxisZ, true,
	                     MAX_INSTANCE, false);

	// Machine Gun専用台形砲身
	m_machineGunBarrelRender.Init("Assets/modelData/tank/TankMachineGunBarrel.tkm", nullptr, 0,
	                              EnModelUpAxis::enModelUpAxisZ, true, MAX_INSTANCE, false);

	// Smasher外装
	m_smasherShellRender.Init("Assets/modelData/tank/TankSmasherShell.tkm", nullptr, 0, EnModelUpAxis::enModelUpAxisZ,
	                          true, MAX_INSTANCE, false);
	m_spikeShellRender.Init("Assets/modelData/tank/TankSpikeShell.tkm", nullptr, 0, EnModelUpAxis::enModelUpAxisZ,
	                        true, MAX_INSTANCE, false);

	m_patternBarrels.Init("Assets/modelData/tank/TankBarrel.tkm", nullptr, 0, EnModelUpAxis::enModelUpAxisZ,
	                     true, PATTERN_BARREL_CAPACITY, false);
	for (int i = 0; i < PATTERN_BARREL_CAPACITY; ++i)
		m_patternBarrels.RemoveInstance(i);
	InitSpecialModels();

	// 最初は全部非表示
	for (int i = 0; i < MAX_INSTANCE; ++i)
	{
		m_bodyRender.RemoveInstance(i);

		m_barrelRender1.RemoveInstance(i);

		m_barrelRender2.RemoveInstance(i);

		m_machineGunBarrelRender.RemoveInstance(i);

		m_smasherShellRender.RemoveInstance(i);
		m_spikeShellRender.RemoveInstance(i);
	}

	return true;
}

// Render
void EnemyRenderer::Render(RenderContext& rc)
{
	// Smasher外装回転
	m_smasherRotationDeg += 90.0f * g_gameTime->GetFrameDeltaTime();
	m_landmineRotationDeg = std::fmod(m_landmineRotationDeg + 135.0f * g_gameTime->GetFrameDeltaTime(), 360.0f);

	if (m_smasherRotationDeg >= 360.0f)
	{
		m_smasherRotationDeg -= 360.0f;
	}

	int instanceNo = 0;
	int patternBarrelCount = 0;
	for (int& count : m_specialCounts)
		count = 0;

	QueryGOs<Enemy>(
	    "enemy",
	    [&](Enemy* enemy)
	    {
		    if (enemy == nullptr)
		    {
			    return true;
		    }

		    if (enemy->IsDead() || enemy->IsCloaked())
		    {
			    return true;
		    }

		    if (instanceNo >= MAX_INSTANCE)
		    {
			    return false;
		    }

		    // 前フレームの同スロットを一旦消す
		    // 進化クラスが違う敵が同じslotに
		    // 入っても前の砲身が残らないようにする。
		    m_barrelRender1.RemoveInstance(instanceNo);

		    m_barrelRender2.RemoveInstance(instanceNo);

		    m_machineGunBarrelRender.RemoveInstance(instanceNo);

		    m_smasherShellRender.RemoveInstance(instanceNo);
		    m_spikeShellRender.RemoveInstance(instanceNo);
		    ClearSpecialBody(instanceNo);

		    // Level Scale
		    const float levelScale = enemy->GetLevelScale();

		    // 中央位置
		    Vector3 modelPosition = enemy->GetPosition();

		    modelPosition.y += 30.0f * levelScale;

		    // 照準方向
		    Vector3 direction = enemy->GetDirection();

		    direction.y = 0.0f;

		    const float directionLengthSquared = direction.x * direction.x + direction.z * direction.z;

		    if (directionLengthSquared <= 0.0001f)
		    {
			    direction = Vector3(0.0f, 0.0f, 1.0f);
		    }
		    else
		    {
			    direction.Normalize();
		    }

		    // 右方向
		    Vector3 right(direction.z, 0.0f, -direction.x);

		    const float rightLengthSquared = right.x * right.x + right.z * right.z;

		    if (rightLengthSquared > 0.0001f)
		    {
			    right.Normalize();
		    }

		    // 本体回転
		    Quaternion bodyRotation = Quaternion::Identity;

		    const float yaw = std::atan2(direction.x, direction.z);

		    bodyRotation.SetRotationDeg(Vector3::AxisY, yaw * 180.0f / PI + 180.0f);

		    // 本体サイズ
		    const Vector3 bodyScale(levelScale, levelScale, levelScale);

		    // 本体
		    const auto type = enemy->GetTankClass();
		    if (type == PlayerEvolution::Necromancer || type == PlayerEvolution::Factory)
			    m_bodyRender.RemoveInstance(instanceNo);
		    else
			    m_bodyRender.UpdateInstancingData(instanceNo, modelPosition, bodyRotation, bodyScale);
		    AppendSpecialModels(*enemy, instanceNo, modelPosition, direction, levelScale);

		    // クラス
		    const EnemyEvolution::TankClass tankClass = enemy->GetTankClass();

		    if (const auto* pattern = EnemyLoadout::Find(tankClass))
		    {
			    for (int i = 0; i < pattern->count && patternBarrelCount < PATTERN_BARREL_CAPACITY; ++i)
			    {
				    const auto& barrel = pattern->barrels[i];
				    const float radians = barrel.angle * PI / 180.0f;
				    const Vector3 facing = direction * std::cos(radians) + right * std::sin(radians);
				    const Vector3 barrelRight(facing.z, 0.0f, -facing.x);
				    const Vector3 base = modelPosition + barrelRight * (barrel.sideOffset * levelScale);
				    const Vector3 scale = Vector3(barrel.width, barrel.width, barrel.length) * levelScale;
				    m_patternBarrels.UpdateInstancingData(patternBarrelCount++, base, CreateBarrelRotation(facing), scale);
			    }
		    }
		    else if (tankClass == PlayerEvolution::Basic)
		    {
			    const Quaternion barrelRotation = CreateBarrelRotation(direction);

			    m_barrelRender1.UpdateInstancingData(instanceNo, modelPosition, barrelRotation, bodyScale);
		    }

		    // Twin
		    else if (tankClass == PlayerEvolution::Twin)
		    {
			    const Quaternion barrelRotation = CreateBarrelRotation(direction);

			    // 左砲身
			    Vector3 leftPosition = modelPosition - right * (TWIN_BARREL_OFFSET * levelScale);

			    // 右砲身
			    Vector3 rightPosition = modelPosition + right * (TWIN_BARREL_OFFSET * levelScale);

			    m_barrelRender1.UpdateInstancingData(instanceNo, leftPosition, barrelRotation, bodyScale);

			    m_barrelRender2.UpdateInstancingData(instanceNo, rightPosition, barrelRotation, bodyScale);
		    }

		    // Sniper
		    else if (tankClass == PlayerEvolution::Sniper)
		    {
			    const Quaternion barrelRotation = CreateBarrelRotation(direction);

			    // Player側Sniperと同じ考え方。
			    const Vector3 sniperScale(levelScale * 0.82f,

			                              levelScale * 0.82f,

			                              levelScale * 1.35f);

			    m_barrelRender1.UpdateInstancingData(instanceNo, modelPosition, barrelRotation, sniperScale);
		    }

		    // Machine Gun
		    else if (tankClass == PlayerEvolution::MachineGun)
		    {
			    const Quaternion barrelRotation = CreateBarrelRotation(direction);

			    // プレイヤーと同じ太さで、先端が広がる砲身を表示する。
			    const Vector3 barrelScale(levelScale * SprayerShotPattern::LARGE_BARREL_WIDTH,
			                              levelScale * SprayerShotPattern::LARGE_BARREL_WIDTH,
			                              levelScale * SprayerShotPattern::LARGE_BARREL_LENGTH);
			    m_machineGunBarrelRender.UpdateInstancingData(instanceNo, modelPosition, barrelRotation, barrelScale);
		    }

		    // Flank Guard
		    else if (tankClass == PlayerEvolution::FlankGuard)
		    {
			    // 正面
			    const Quaternion frontRotation = CreateBarrelRotation(direction);

			    m_barrelRender1.UpdateInstancingData(instanceNo, modelPosition, frontRotation, bodyScale);

			    // 後方
			    const Vector3 backDirection = direction * -1.0f;

			    const Quaternion backRotation = CreateBarrelRotation(backDirection);

			    m_barrelRender2.UpdateInstancingData(instanceNo, modelPosition, backRotation, bodyScale);
		    }

		    // Smasher
		    else if (PlayerEvolution::IsSmasherFamily(tankClass))
		    {
			    // 砲身なし。

			    Quaternion shellRotation = Quaternion::Identity;

			    const bool spike = tankClass == PlayerEvolution::Spike;
			    shellRotation.SetRotationDeg(Vector3::AxisY, m_smasherRotationDeg * (spike ? 2.0f : 1.0f));
			    auto& shell = spike ? m_spikeShellRender : m_smasherShellRender;
			    shell.UpdateInstancingData(instanceNo, modelPosition, shellRotation, bodyScale);
		    }

		    // Sprayer
		    else if (tankClass == PlayerEvolution::Sprayer)
		    {
			    const Quaternion barrelRotation = CreateBarrelRotation(direction);

			    // 太い円錐台と、その先へ伸びる細い円柱を同じ軸で重ねる。
			    const Vector3 largeScale(levelScale * SprayerShotPattern::LARGE_BARREL_WIDTH,
			                             levelScale * SprayerShotPattern::LARGE_BARREL_WIDTH,
			                             levelScale * SprayerShotPattern::LARGE_BARREL_LENGTH);
			    const Vector3 smallScale(levelScale * SprayerShotPattern::SMALL_BARREL_WIDTH,
			                             levelScale * SprayerShotPattern::SMALL_BARREL_WIDTH,
			                             levelScale * SprayerShotPattern::SMALL_BARREL_LENGTH);
			    m_machineGunBarrelRender.UpdateInstancingData(instanceNo, modelPosition, barrelRotation, largeScale);
			    m_barrelRender1.UpdateInstancingData(instanceNo, modelPosition, barrelRotation, smallScale);
		    }

		    ++instanceNo;

		    return true;
	    });

	// 前フレームで多かった分を削除
	for (int i = instanceNo; i < m_previousInstanceCount; ++i)
	{
		m_bodyRender.RemoveInstance(i);

		m_barrelRender1.RemoveInstance(i);

		m_barrelRender2.RemoveInstance(i);

		m_machineGunBarrelRender.RemoveInstance(i);

		m_smasherShellRender.RemoveInstance(i);
		m_spikeShellRender.RemoveInstance(i);
		ClearSpecialBody(i);
	}

	m_previousInstanceCount = instanceNo;
	for (int i = patternBarrelCount; i < m_previousPatternBarrels; ++i)
		m_patternBarrels.RemoveInstance(i);
	m_previousPatternBarrels = patternBarrelCount;

	// 一括描画
	m_bodyRender.Draw(rc);

	m_barrelRender1.Draw(rc);

	m_barrelRender2.Draw(rc);
	if (patternBarrelCount > 0)
		m_patternBarrels.Draw(rc);

	m_machineGunBarrelRender.Draw(rc);

	m_smasherShellRender.Draw(rc);
	m_spikeShellRender.Draw(rc);
	DrawSpecialModels(rc);
}
