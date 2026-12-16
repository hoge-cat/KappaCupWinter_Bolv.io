#include "stdafx.h"
#include "BulletRenderer.h"
#include "Bullet.h"
#include "TankStatsFormula.h"
#include "TrapperSettings.h"

bool BulletRenderer::Start()
{
	// 弾モデルをインスタンシング対応で初期化
	m_modelRender.Init("Assets/modelData/tank/Bullet.tkm", nullptr, 0, EnModelUpAxis::enModelUpAxisY, true,
	                   MAX_INSTANCE, false);
	m_skimmerBarrelRender.Init("Assets/modelData/tank/SkimmerShellBarrel.tkm", nullptr, 0, enModelUpAxisZ, true,
	                          MAX_SKIMMER_BARRELS, false);
	m_rocketNozzleRender.Init("Assets/modelData/tank/RocketeerNozzle.tkm", nullptr, 0, enModelUpAxisZ, true,
	                         MAX_SKIMMER_BARRELS, false);
	for (int i = 0; i < MAX_SKIMMER_BARRELS; ++i)
	{
		m_skimmerBarrelRender.RemoveInstance(i);
		m_rocketNozzleRender.RemoveInstance(i);
	}

	m_droneRender.Init("Assets/modelData/shape/ShapeTriangle.tkm", nullptr, 0, enModelUpAxisY, true,
	                   TrapperSettings::TRIANGLE_DRONE_RENDER_LIMIT, false, "Assets/shader/preProcess/DroneSurface.fx");
	for (int i = 0; i < TrapperSettings::TRIANGLE_DRONE_RENDER_LIMIT; ++i)
		m_droneRender.RemoveInstance(i);

	m_squareDroneRender.Init("Assets/modelData/shape/ShapeBox.tkm", nullptr, 0, enModelUpAxisY, true,
	                         TrapperSettings::NECROMANCER_MAX_DRONES, false, "Assets/shader/preProcess/SquareDroneSurface.fx");
	for (int i = 0; i < TrapperSettings::NECROMANCER_MAX_DRONES; ++i)
		m_squareDroneRender.RemoveInstance(i);

	m_factoryDroneBody.Init("Assets/modelData/tank/TankBody.tkm", nullptr, 0, enModelUpAxisZ, true,
	                        TrapperSettings::FACTORY_DRONE_LIMIT, false);
	m_factoryDroneBarrel.Init("Assets/modelData/tank/TankBarrel.tkm", nullptr, 0, enModelUpAxisZ, true,
	                          TrapperSettings::FACTORY_DRONE_LIMIT, false);
	for (int i = 0; i < TrapperSettings::FACTORY_DRONE_LIMIT; ++i)
	{
		m_factoryDroneBody.RemoveInstance(i);
		m_factoryDroneBarrel.RemoveInstance(i);
	}

	// 最初は全インスタンスを非表示。
	for (int i = 0; i < MAX_INSTANCE; ++i)
	{
		m_modelRender.RemoveInstance(i);
	}

	return true;
}

void BulletRenderer::Render(RenderContext& rc)
{
	int instanceNo = 0;
	int droneCount = 0;
	int squareDroneCount = 0;
	int factoryDroneCount = 0;
	int skimmerBarrelCount = 0;
	int rocketNozzleCount = 0;

	// 現在存在している自機弾を集める
	QueryGOs<Bullet>("bullet",
	                 [&](Bullet* bullet)
	                 {
		                 if (bullet == nullptr || bullet->IsDead())
		                 {
			                 return true;
		                 }

		                 if (bullet->IsFactoryDrone())
		                 {
			                 if (factoryDroneCount < TrapperSettings::FACTORY_DRONE_LIMIT)
			                 {
				                 const auto& facing = bullet->GetFactoryFacing();
				                 Quaternion rotation = Quaternion::Identity;
				                 rotation.SetRotationDeg(Vector3::AxisY, std::atan2(facing.x, facing.z) * 57.29578f + 180.0f);
				                 const float scale = bullet->GetLevelScale() * TrapperSettings::FACTORY_DRONE_SCALE;
				                 m_factoryDroneBody.UpdateInstancingData(factoryDroneCount, bullet->GetPosition(), rotation,
				                                                         Vector3(scale, scale, scale));
				                 m_factoryDroneBarrel.UpdateInstancingData(factoryDroneCount++, bullet->GetPosition(), rotation,
				                                                           Vector3(scale, scale, scale));
			                 }
			                 return true;
		                 }

		                 if (bullet->IsDrone())
		                 {
			                 const bool square = bullet->IsSquareDrone();
				             int& count = square ? squareDroneCount : droneCount;
				             const int capacity = square ? TrapperSettings::NECROMANCER_MAX_DRONES : TrapperSettings::TRIANGLE_DRONE_RENDER_LIMIT;
				             if (count < capacity)
			                 {
				                 const Vector3& direction = bullet->GetDirection();
				                 Quaternion rotation = Quaternion::Identity;
				                 rotation.SetRotationDeg(Vector3::AxisY, std::atan2(direction.x, direction.z) * 57.29578f + (square ? 0.0f : 180.0f));
				                 const float scale = bullet->GetLevelScale() * (square ? 1.0f : bullet->IsBattleshipDrone()
				                     ? TrapperSettings::BATTLESHIP_DRONE_SCALE : TrapperSettings::DRONE_MODEL_SCALE);
				                 auto& renderer = square ? m_squareDroneRender : m_droneRender;
				                 const Vector3 position = square ? bullet->GetPosition() - direction * 21.0f : bullet->GetPosition();
				                 renderer.UpdateInstancingData(count++, position, rotation,
				                     Vector3(scale, scale, scale));
			                 }
			                 return true;
		                 }

		                 // 通常弾が上限でもドローンは別枠で描画する。
		                 if (instanceNo >= MAX_INSTANCE)
		                 {
			                 return true;
		                 }

		                 // 位置
		                 const Vector3& position = bullet->GetPosition();

		                 // 回転
		                 // 現在の弾は球なので、
		                 // 回転させる必要はない。
		                 Quaternion rotation = Quaternion::Identity;

		                 // サイズ
		                 const float levelScale = bullet->GetLevelScale();

		                 const Vector3 scale(levelScale, levelScale, levelScale);

		                 // インスタンス情報更新
		                 m_modelRender.UpdateInstancingData(instanceNo, position, rotation, scale);
		                 if (bullet->IsRocket())
		                 {
			                 if (rocketNozzleCount < MAX_SKIMMER_BARRELS)
			                 {
				                 const auto& facing = bullet->GetDirection();
				                 rotation.SetRotationDeg(Vector3::AxisY, std::atan2(facing.x, facing.z) * 57.2957795f);
				                 m_rocketNozzleRender.UpdateInstancingData(rocketNozzleCount++, position, rotation, scale);
			                 }
		                 }
		                 else if (bullet->HasPayload() && skimmerBarrelCount + 2 <= MAX_SKIMMER_BARRELS)
		                 {
			                 constexpr float width = TankStatsFormula::SKIMMER_PROJECTILE_BARREL_WIDTH;
			                 const Vector3 barrelScale = Vector3(width, width,
			                     TankStatsFormula::SKIMMER_PROJECTILE_BARREL_LENGTH) * levelScale;
			                 const float yaw = bullet->GetSkimmerAngle() + 180.0f;
			                 for (int i = 0; i < 2; ++i)
			                 {
				                 rotation.SetRotationDeg(Vector3::AxisY, yaw + i * 180.0f);
				                 m_skimmerBarrelRender.UpdateInstancingData(skimmerBarrelCount++, position, rotation, barrelScale);
			                 }
		                 }

		                 ++instanceNo;

		                 return true;
	                 });

	// 前フレームで使っていた余分な弾を消す
	for (int i = instanceNo; i < m_previousInstanceCount; ++i)
	{
		m_modelRender.RemoveInstance(i);
	}

	m_previousInstanceCount = instanceNo;

	// 全自機弾をまとめて描画
	m_modelRender.Draw(rc);
	for (int i = skimmerBarrelCount; i < m_previousSkimmerBarrelCount; ++i)
		m_skimmerBarrelRender.RemoveInstance(i);
	m_previousSkimmerBarrelCount = skimmerBarrelCount;
	m_skimmerBarrelRender.Draw(rc);
	for (int i = rocketNozzleCount; i < m_previousRocketNozzleCount; ++i)
		m_rocketNozzleRender.RemoveInstance(i);
	m_previousRocketNozzleCount = rocketNozzleCount;
	m_rocketNozzleRender.Draw(rc);
	for (int i = droneCount; i < m_previousDroneCount; ++i)
		m_droneRender.RemoveInstance(i);
	m_previousDroneCount = droneCount;
	m_droneRender.Draw(rc);
	for (int i = squareDroneCount; i < m_previousSquareDroneCount; ++i)
		m_squareDroneRender.RemoveInstance(i);
	m_previousSquareDroneCount = squareDroneCount;
	m_squareDroneRender.Draw(rc);
	for (int i = factoryDroneCount; i < m_previousFactoryDroneCount; ++i)
	{
		m_factoryDroneBody.RemoveInstance(i);
		m_factoryDroneBarrel.RemoveInstance(i);
	}
	m_previousFactoryDroneCount = factoryDroneCount;
	m_factoryDroneBody.Draw(rc);
	m_factoryDroneBarrel.Draw(rc);
}
