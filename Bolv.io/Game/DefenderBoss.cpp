#include "stdafx.h"
#include "DefenderBoss.h"
#include "Player.h"
#include "Game.h"
#include "EnemyBullet.h"
#include "ShapeBox.h"
#include "AudioManager.h"
#include "BulletImpact.h"
#include "InGameUI.h"
#include <cmath>
#include <random>

namespace
{
	constexpr float PI = 3.14159265f;
	constexpr float BODY_RADIUS = 150;
	constexpr float BODY_HEIGHT = 96;
	constexpr float TURRET_HEIGHT = BODY_HEIGHT + 13;
	constexpr float TURRET_DISTANCE = 78;
	constexpr float TURRET_BARREL_LENGTH = 54;
	// 砲身の配置距離70 + モデル先端85に合わせ、砲口のすぐ外から発射する。
	constexpr float TRAP_MUZZLE_DISTANCE = 156;
	constexpr float TARGET_RANGE = 1100;
	constexpr int BODY_DAMAGE = 40;
	constexpr int MAX_PROJECTILES = 96;
	constexpr float WARNING_DURATION = 3.0f;
	constexpr float WARNING_PANEL_WIDTH = 1100.0f;
	constexpr float WARNING_PANEL_HEIGHT = 180.0f;
	constexpr float WARNING_PANEL_Y = 120.0f;
	constexpr float WARNING_PULSE_PERIOD = 0.85f;
	constexpr float SHOT_INTERVAL = 0.35f;
	constexpr float REGENERATION_PER_SECOND = 1.5f;
	constexpr float REGENERATION_DELAY = 3.0f;
	constexpr float TRAP_INTERVAL = 1.2f;
	constexpr float DEFEAT_DURATION = 2.6f;
	constexpr float DEFEAT_BURST_TIMES[] = {0.16f, 0.34f, 0.54f, 0.79f};

	struct ProjectileParameters
	{
		int damage;
		float speed;
		int penetration;
		int collisionDamage;
		float scale;
	};

	const ProjectileParameters BULLET = {12, 420.0f, 500, 200, 1.3f};
	const ProjectileParameters TRAP = {24, 260.0f, 1800, 500, 2.2f};

	Vector3 Direction(float angle)
	{
		return Vector3(std::sin(angle), 0, std::cos(angle));
	}

	// 図形の中心を本体の三角形から離す最小移動量を求める。
	// 本体の外接円では判定せず、辺と頂点を使って空いている角を押さないようにする。
	Vector3 GetShapePush(const Vector3& center, float rotation, float radius)
	{
		bool inside = true;
		float nearestDistanceSq = -1.0f;
		Vector3 nearestPoint = Vector3::Zero;
		Vector3 nearestNormal = Vector3::Zero;
		for (int i = 0; i < 3; ++i)
		{
			const Vector3 a = Direction(rotation + PI - i * 2 * PI / 3) * BODY_RADIUS;
			const Vector3 b = Direction(rotation + PI - (i + 1) * 2 * PI / 3) * BODY_RADIUS;
			const Vector3 edge = b - a;
			const float edgeLengthSq = edge.x * edge.x + edge.z * edge.z;
			const float edgeLength = std::sqrt(edgeLengthSq);
			const Vector3 normal(edge.z / edgeLength, 0, -edge.x / edgeLength);
			const Vector3 relative = center - a;
			if (relative.x * normal.x + relative.z * normal.z > 0)
			{
				inside = false;
			}
			const float projection = (relative.x * edge.x + relative.z * edge.z) / edgeLengthSq;
			const float t = std::fmax(0.0f, std::fmin(1.0f, projection));
			const Vector3 point = a + edge * t;
			const Vector3 difference = center - point;
			const float distanceSq = difference.x * difference.x + difference.z * difference.z;
			if (nearestDistanceSq < 0 || distanceSq < nearestDistanceSq)
			{
				nearestDistanceSq = distanceSq;
				nearestPoint = point;
				nearestNormal = normal;
			}
		}
		const float distance = std::sqrt(nearestDistanceSq);
		// わずかな隙間を残し、接触境界で毎フレーム押し戻されるちらつきを防ぐ。
		constexpr float SEPARATION_MARGIN = 0.5f;
		if (inside)
		{
			return nearestNormal * (radius + distance + SEPARATION_MARGIN);
		}
		if (distance >= radius)
		{
			return Vector3::Zero;
		}
		const Vector3 away = (distance > 0.0001f) ? (center - nearestPoint) / distance : nearestNormal;
		return away * (radius - distance + SEPARATION_MARGIN);
	}

	Quaternion Rotation(float angle)
	{
		Quaternion rotation = Quaternion::Identity;
		rotation.SetRotationDeg(Vector3::AxisY, angle * 180 / PI);
		return rotation;
	}
} // namespace

bool DefenderBoss::Start()
{
	m_body.Init("Assets/modelData/boss/DefenderBody.tkm", nullptr, 0, enModelUpAxisY);
	for (int i = 0; i < 3; ++i)
	{
		m_turrets[i].Init("Assets/modelData/boss/DefenderTurret.tkm", nullptr, 0, enModelUpAxisY);
		m_turretBarrels[i].Init("Assets/modelData/boss/DefenderBarrel.tkm", nullptr, 0, enModelUpAxisY);
		m_launchers[i].Init("Assets/modelData/boss/DefenderLauncher.tkm", nullptr, 0, enModelUpAxisY);
	}
	m_muzzleSmoke.Init();
	// 弾の衝突処理はEnemyBulletと共通。ここではボス弾の見た目だけをまとめて描く。
	m_bullets.Init("Assets/modelData/boss/DefenderBullet.tkm", nullptr, 0, enModelUpAxisY, true, MAX_PROJECTILES);
	m_traps.Init("Assets/modelData/boss/DefenderTrap.tkm", nullptr, 0, enModelUpAxisY, true, MAX_PROJECTILES);
	for (int i = 0; i < MAX_PROJECTILES; ++i)
	{
		m_bullets.RemoveInstance(i);
		m_traps.RemoveInstance(i);
	}
	BolvUI::Rect(m_barBackground, 808, 26, 0, 460, Vector4(0.13f, 0.13f, 0.16f, 1));
	BolvUI::Rect(m_barFill, 800, 18, 0, 460, Vector4(0.94f, 0.25f, 0.30f, 1));
	BolvUI::Center(m_name, L"Defender", 0, 505, 0.65f);
	m_name.SetShadowParam(true, 2.0f, Vector4(0.05f, 0.05f, 0.05f, 1));
	BolvUI::Rect(m_warningPanel, WARNING_PANEL_WIDTH, WARNING_PANEL_HEIGHT, 0, WARNING_PANEL_Y,
	             Vector4(0, 0, 0, 0.62f));
	for (int i = 0; i < 2; ++i)
	{
		const float sign = i == 0 ? -1.0f : 1.0f;
		const float horizontalY = WARNING_PANEL_Y + sign * (WARNING_PANEL_HEIGHT * 0.5f + 5.0f);
		const float verticalX = sign * (WARNING_PANEL_WIDTH * 0.5f + 5.0f);
		const Vector4 transparent(1, 0.10f, 0.14f, 0);
		BolvUI::Rect(m_warningGlow[i], WARNING_PANEL_WIDTH + 24, 14, 0, horizontalY, transparent);
		BolvUI::Rect(m_warningGlow[i + 2], 14, WARNING_PANEL_HEIGHT + 8, verticalX, WARNING_PANEL_Y, transparent);
		BolvUI::Rect(m_warningFrame[i], WARNING_PANEL_WIDTH + 14, 3, 0, horizontalY, transparent);
		BolvUI::Rect(m_warningFrame[i + 2], 3, WARNING_PANEL_HEIGHT + 13, verticalX, WARNING_PANEL_Y, transparent);
	}
	BolvUI::Center(m_warning, L"警告：Defenderが接近中", 0, 145, 1.0f);
	BolvUI::Center(m_warningHint, L"まもなく大型ボスが出現します", 0, 80, 0.65f);
	m_warning.SetShadowParam(true, 2.0f, Vector4(0.05f, 0.05f, 0.05f, 1));
	m_warningHint.SetShadowParam(true, 1.5f, Vector4(0.05f, 0.05f, 0.05f, 1));
	BolvUI::Rect(m_defeatDimmer, UI_SPACE_WIDTH, UI_SPACE_HEIGHT, 0, 0, Vector4(0.025f, 0.045f, 0.075f, 0));
	BolvUI::Rect(m_defeatAccent, 390, 3, 0, -42, Vector4(0.30f, 0.85f, 1, 0));
	BolvUI::Center(m_defeatHeading, L"Defender 撃破", 0, 0, 1.45f);
	return true;
}

void DefenderBoss::BeginWarning(const Player& player)
{
	// 自機の近くへ突然重ならないよう、距離を満たした外周候補から選ぶ。
	std::array<Vector3, 8> candidates;
	int count = 0;
	for (int i = 0; i < 8; ++i)
	{
		Vector3 position = Direction(i * PI / 4) * 1100;
		Vector3 difference = position - player.GetPosition();
		if (difference.x * difference.x + difference.z * difference.z >= 700 * 700)
		{
			candidates[count++] = position;
		}
	}
	static std::mt19937 random(std::random_device{}());
	m_position = candidates[std::uniform_int_distribution<int>(0, count - 1)(random)];
	// ボス戦の開始時に通常敵と敵弾を整理し、混戦を持ち越さない。
	if (auto* game = FindGO<Game>("game"))
	{
		game->StopEnemyCombat();
	}
	m_state = State::Warning;
	m_warningTimer = WARNING_DURATION;
	AudioManager::PlayBossWarningSE();
}

void DefenderBoss::Update()
{
	auto* player = FindGO<Player>("player");
	auto* game = FindGO<Game>("game");
	if (!player || !game || !game->IsReady() || player->GetHealth().IsDead())
	{
		return;
	}
	const float deltaTime = g_gameTime->GetFrameDeltaTime();
	m_muzzleSmoke.Update(deltaTime);
	switch (m_state)
	{
	case State::Waiting:
		if (game->IsDefenderEncounterReady())
		{
			BeginWarning(*player);
		}
		break;
	case State::Warning:
		m_warningTimer -= deltaTime;
		if (m_warningTimer <= 0)
		{
			m_state = State::Fighting;
			UpdateModels();
			BulletImpact::EmitDestruction(m_position + Vector3(0, 48, 0), 2, Vector4(0.95f, 0.35f, 0.25f, 1));
			AudioManager::PlayBossArrivalSE();
		}
		break;
	case State::Fighting:
		UpdateFight(*player, deltaTime);
		break;
	case State::Defeated:
		UpdateDefeat(deltaTime);
		break;
	}
}

void DefenderBoss::UpdateDefeat(float deltaTime)
{
	m_defeatTimer = std::fmax(0.0f, m_defeatTimer - deltaTime);
	const float elapsed = DEFEAT_DURATION - m_defeatTimer;
	while (m_nextDefeatBurst < 4 && elapsed >= DEFEAT_BURST_TIMES[m_nextDefeatBurst])
	{
		const bool finalBurst = m_nextDefeatBurst == 3;
		const Vector3 burstPosition = finalBurst
		    ? m_position + Vector3::AxisY * (BODY_HEIGHT * 0.5f)
		    : m_turretPositions[m_nextDefeatBurst];
		BulletImpact::EmitDestruction(burstPosition, finalBurst ? 5.0f : 2.0f, Vector4(1, 0.53f, 0.25f, 1));
		if (finalBurst)
			AudioManager::PlayBossFinalBlastSE();
		else
			AudioManager::PlayBossTurretBurstSE();
		++m_nextDefeatBurst;
	}

	const float textAlpha = BolvUI::Clamp01((elapsed - 0.80f) / 0.30f) *
	                        BolvUI::Clamp01(m_defeatTimer / 0.38f);
	const float transition = BolvUI::Clamp01((0.48f - m_defeatTimer) / 0.48f);
	const float dim = 0.62f * textAlpha;
	m_defeatDimmer.SetMulColor(Vector4(
	    0.025f + (BolvUI::CLEAR_RESULT_BACKGROUND.x - 0.025f) * transition,
	    0.045f + (BolvUI::CLEAR_RESULT_BACKGROUND.y - 0.045f) * transition,
	    0.075f + (BolvUI::CLEAR_RESULT_BACKGROUND.z - 0.075f) * transition,
	    dim + (1.0f - dim) * transition));
	m_defeatAccent.SetMulColor(Vector4(0.30f, 0.85f, 1, textAlpha));
	m_defeatHeading.SetColor(Vector4(0.85f, 0.96f, 1, textAlpha));
	m_defeatHeading.SetShadowParam(true, 2.0f, Vector4(0.02f, 0.04f, 0.08f, textAlpha));
}

void DefenderBoss::UpdateModels()
{
	// モデルは上下対称。半分だけ持ち上げて底面を地面に合わせる。
	m_body.SetPosition(m_position + Vector3(0, BODY_HEIGHT * 0.5f, 0));
	m_body.SetRotation(Rotation(m_rotation));
	m_body.Update();
	for (int i = 0; i < 3; ++i)
	{
		const float angle = m_rotation + PI - i * 2 * PI / 3;
		m_turretPositions[i] = m_position + Direction(angle) * TURRET_DISTANCE + Vector3(0, TURRET_HEIGHT, 0);
		m_turrets[i].SetPosition(m_turretPositions[i]);
		m_turrets[i].Update();
		m_turretBarrels[i].SetPosition(m_turretPositions[i]);
		m_turretBarrels[i].Update();
		m_launchers[i].SetPosition(m_position - Direction(angle) * 70 + Vector3(0, BODY_HEIGHT * 0.5f, 0));
		m_launchers[i].SetRotation(Rotation(angle + PI));
		m_launchers[i].Update();
	}
}

void DefenderBoss::Fire(const Vector3& position, const Vector3& direction, bool trap)
{
	int count = 0;
	QueryGOs<EnemyBullet>("enemyBullet",
	                      [&](EnemyBullet* bullet)
	                      {
		                      if (bullet->IsBossProjectile() && !bullet->IsDead())
		                      {
			                      ++count;
		                      }
		                      return true;
	                      });
	if (count >= MAX_PROJECTILES)
	{
		return;
	}
	auto* bullet = NewGO<EnemyBullet>(0, "enemyBullet");
	if (!bullet)
	{
		return;
	}
	const ProjectileParameters& parameters = trap ? TRAP : BULLET;
	bullet->Init(position, direction, parameters.damage, parameters.speed, parameters.penetration,
	             parameters.collisionDamage, parameters.scale, nullptr);
	// Defenderは図形と敵対しない。後から追加する別系統のボスとは分けて指定する。
	bullet->ConfigureBossProjectile(trap, direction, true);
	m_muzzleSmoke.Emit(position, direction, trap ? 2.0f : 1.4f);
}

void DefenderBoss::UpdateFight(Player& player, float deltaTime)
{
	m_rotation = std::fmod(m_rotation + deltaTime * 0.25f, 2 * PI);
	m_flash -= deltaTime;
	m_contactTimer -= deltaTime;
	Vector3 difference = player.GetPosition() - m_position;
	difference.y = 0;
	const float distance = difference.Length();
	// 索敵範囲外でもゆっくり漂い、静止した砲台にはしない。
	Vector3 desiredVelocity = Direction(m_rotation + PI * 0.5f) * 8;
	const bool canTargetPlayer = !player.IsCloaked() && distance < TARGET_RANGE;
	if (canTargetPlayer && distance > 0.001f)
	{
		difference.Normalize();
		// 接近・後退・横移動をつなぎ、近距離で棒立ちになるのを避ける。
		if (distance > 650)
		{
			desiredVelocity = difference * 24;
		}
		else if (distance < 380)
		{
			desiredVelocity = difference * -12;
		}
		else
		{
			desiredVelocity = Vector3(-difference.z, 0, difference.x) * 12;
		}
	}
	m_velocity += (desiredVelocity - m_velocity) * (1.0f - std::exp(-2.0f * deltaTime));
	m_position += m_velocity * deltaTime;
	if (m_position.x < -1300)
	{
		m_position.x = -1300;
	}
	if (m_position.x > 1300)
	{
		m_position.x = 1300;
	}
	if (m_position.z < -1300)
	{
		m_position.z = -1300;
	}
	if (m_position.z > 1300)
	{
		m_position.z = 1300;
	}
	UpdateShapeContact(deltaTime);
	UpdateModels();
	for (int i = 0; i < 3; ++i)
	{
		m_shotTimers[i] -= deltaTime;
		m_recoil[i] *= std::exp(-12.0f * deltaTime);
		Vector3 aim = player.GetPosition() + Vector3(0, 30, 0) - m_turretPositions[i];
		if (canTargetPlayer && aim.LengthSq() > 0.001f)
		{
			aim.Normalize();
			// 台座は水平旋回だけを行う。砲身を別モデルにし、上下の照準で台座が転がるのを防ぐ。
			const float yaw = std::atan2(aim.x, aim.z);
			const float horizontalLength = std::sqrt(aim.x * aim.x + aim.z * aim.z);
			Quaternion pitch = Quaternion::Identity;
			pitch.SetRotationDeg(Vector3::AxisX, -std::atan2(aim.y, horizontalLength) * 180 / PI);
			m_turrets[i].SetRotation(Rotation(yaw));
			m_turrets[i].Update();
			m_turretBarrels[i].SetPosition(m_turretPositions[i] - aim * m_recoil[i]);
			m_turretBarrels[i].SetRotation(Rotation(yaw) * pitch);
			m_turretBarrels[i].Update();
			if (m_shotTimers[i] <= 0)
			{
				Fire(m_turretPositions[i] + aim * TURRET_BARREL_LENGTH, aim, false);
				m_shotTimers[i] = SHOT_INTERVAL;
				m_recoil[i] = 7;
			}
		}
	}
	m_trapTimer -= deltaTime;
	if (m_trapTimer <= 0)
	{
		for (int i = 0; i < 3; ++i)
		{
			const Vector3 direction = Direction(m_rotation - i * 2 * PI / 3);
			Fire(m_position + direction * TRAP_MUZZLE_DISTANCE + Vector3(0, BODY_HEIGHT * 0.5f, 0), direction, true);
		}
		m_trapTimer = TRAP_INTERVAL;
	}
	const float recoveryTime = std::fmax(0.0f, deltaTime - m_regenerationDelayRemaining);
	m_regenerationDelayRemaining = std::fmax(0.0f, m_regenerationDelayRemaining - deltaTime);
	m_hp = std::fmin(static_cast<double>(MAX_HP), m_hp + recoveryTime * REGENERATION_PER_SECOND);
	const Vector3 playerCenter = player.GetPosition() + Vector3(0, 30, 0);
	if (m_contactTimer <= 0 && IsHit(playerCenter, playerCenter, player.GetCollisionRadius()))
	{
		player.TakeDamage(BODY_DAMAGE);
		player.AddKnockback(player.GetPosition() - m_position, 180);
		TakeDamage(player.GetBodyDamageVsTank());
		m_contactTimer = 0.5f;
	}
}

void DefenderBoss::UpdateShapeContact(float deltaTime)
{
	// 図形を押しのけても、Defender自身は減速・被弾させない。
	// 図形のHPも減らさず、破壊報酬や撃破エフェクトは発生させない。
	QueryGOs<ShapeBox>("shapeBox",
	                   [&](ShapeBox* shape)
	                   {
		                   if (!shape || !shape->IsAlive())
		                   {
			                   return true;
		                   }
		                   Vector3 center = shape->GetCenter() - m_position;
		                   center.y = 0;
		                   const Vector3 push = GetShapePush(center, m_rotation, shape->GetCollisionRadius());
		                   if (push.LengthSq() > 0.0001f)
		                   {
			                   shape->SetPosition(shape->GetPosition() + push);
			                   shape->AddImpulse(push, 24.0f * deltaTime);
		                   }
		                   return true;
	                   });
}

bool DefenderBoss::IsHit(const Vector3& start, const Vector3& end, float radius) const
{
	if (m_state != State::Fighting)
	{
		return false;
	}
	auto local = [&](const Vector3& point)
	{
		const Vector3 p = point - m_position;
		const float c = std::cos(m_rotation), s = std::sin(m_rotation);
		return Vector3(c * p.x - s * p.z, p.y, s * p.x + c * p.z);
	};
	const Vector3 a = local(start), movement = local(end) - a;
	float enter = 0, exit = 1;
	auto plane = [&](float distance, float speed)
	{
		if (std::fabs(speed) < 0.000001f)
		{
			return distance <= 0;
		}
		const float t = -distance / speed;
		if (speed < 0)
		{
			if (t > enter)
			{
				enter = t;
			}
		}
		else if (t < exit)
		{
			exit = t;
		}
		return enter <= exit;
	};
	if (!plane(-a.y - radius, -movement.y) || !plane(a.y - (TURRET_HEIGHT + 10) - radius, movement.y))
	{
		return false;
	}
	for (int i = 0; i < 3; ++i)
	{
		// モデル生成時の三角形と同じ頂点順を使う。
		const Vector3 p = Direction(PI - i * 2 * PI / 3) * BODY_RADIUS;
		const Vector3 q = Direction(PI - (i + 1) * 2 * PI / 3) * BODY_RADIUS;
		const Vector3 edge = q - p;
		const float length = edge.Length();
		const float nx = edge.z / length, nz = -edge.x / length;
		if (!plane((a.x - p.x) * nx + (a.z - p.z) * nz - radius, movement.x * nx + movement.z * nz))
		{
			return false;
		}
	}
	return true;
}

bool DefenderBoss::HitByProjectile(const Vector3& start, const Vector3& end, float radius, float damage,
                                   float& penetration)
{
	auto* boss = FindGO<DefenderBoss>("defenderBoss");
	if (!boss || damage <= 0 || penetration <= 0 || !boss->IsHit(start, end, radius))
	{
		return false;
	}
	// 通常戦車と同じ貫通力の単位で、ボスの体当たり威力を弾の消耗へ換算する。
	constexpr int COST = BODY_DAMAGE * 100;
	float actualDamage = damage;
	if (penetration < COST)
	{
		actualDamage = damage * (penetration / static_cast<float>(COST));
	}
	boss->TakeDamage(actualDamage);
	penetration -= COST;
	return true;
}

void DefenderBoss::TakeDamage(float damage)
{
	if (m_state != State::Fighting || damage <= 0)
	{
		return;
	}
	if (m_flash <= 0)
	{
		BulletImpact::Emit(m_position + Vector3(0, BODY_HEIGHT, 0), 1.0f, true);
	}
	m_hp -= damage;
	m_regenerationDelayRemaining = REGENERATION_DELAY;
	m_flash = 0.12f;
	if (m_hp < 0.0001f)
	{
		m_hp = 0.0f;
	}
	if (m_hp > 0)
	{
		return;
	}
	m_hp = 0;
	m_state = State::Defeated;
	m_defeatTimer = DEFEAT_DURATION;
	UpdateDefeat(0.0f);
	BulletImpact::EmitDestruction(m_position + Vector3(0, BODY_HEIGHT * 0.5f, 0), 4, Vector4(0.95f, 0.3f, 0.3f, 1));
	if (auto* audio = FindGO<AudioManager>("audioManager"))
	{
		audio->StopBGM();
	}
	AudioManager::PlayBossBreakSE();
	if (auto* player = FindGO<Player>("player"))
	{
		constexpr int defeatBonus = 30000;
		player->AddExperience(defeatBonus);
	}
	// 敵側の停止と破棄はGameにまとめ、ボスから通常敵の所有関係を操作しない。
	if (auto* game = FindGO<Game>("game"))
	{
		game->StopEnemyCombat();
	}
}

void DefenderBoss::Render(RenderContext& rc)
{
	if (m_state == State::Warning)
	{
		const float elapsed = WARNING_DURATION - m_warningTimer;
		const float pulse = 0.5f + 0.5f * std::cos(elapsed * (2.0f * PI / WARNING_PULSE_PERIOD));
		for (auto& glow : m_warningGlow)
		{
			glow.SetMulColor(Vector4(1, 0.06f, 0.10f, 0.04f + 0.20f * pulse));
			glow.Draw(rc);
		}
		for (auto& edge : m_warningFrame)
		{
			edge.SetMulColor(Vector4(1, 0.16f, 0.20f, 0.20f + 0.70f * pulse));
			edge.Draw(rc);
		}
		m_warningPanel.Draw(rc);
		m_warning.Draw(rc);
		m_warningHint.Draw(rc);
	}
	m_muzzleSmoke.Draw();
	const bool defeated = m_state == State::Defeated;
	if (m_state == State::Fighting || (defeated && m_nextDefeatBurst < 4))
	{
		m_body.Draw(rc);
		for (int i = 0; i < 3; ++i)
		{
			m_launchers[i].Draw(rc);
			m_turrets[i].Draw(rc);
			m_turretBarrels[i].Draw(rc);
		}
	}
	if (defeated)
	{
		m_defeatDimmer.Draw(rc);
		m_defeatAccent.Draw(rc);
		m_defeatHeading.Draw(rc);
	}
	if (m_state != State::Fighting)
		return;

	int counts[2] = {};
	QueryGOs<EnemyBullet>("enemyBullet",
	                      [&](EnemyBullet* bullet)
	                      {
		                      if (!bullet->IsBossProjectile() || bullet->IsDead())
		                      {
			                      return true;
		                      }
		                      const int type = bullet->IsBossTrap() ? 1 : 0;
		                      if (counts[type] >= MAX_PROJECTILES)
		                      {
			                      return true;
		                      }
		                      auto& model = type ? m_traps : m_bullets;
		                      const float scale = bullet->GetLevelScale();
		                      model.UpdateInstancingData(counts[type]++, bullet->GetPosition(), Rotation(m_rotation),
		                                                 Vector3(scale, scale, scale));
		                      return true;
	                      });
	ModelRender* models[] = {&m_bullets, &m_traps};
	for (int type = 0; type < 2; ++type)
	{
		for (int i = counts[type]; i < m_previousProjectileCounts[type]; ++i)
		{
			models[type]->RemoveInstance(i);
		}
		m_previousProjectileCounts[type] = counts[type];
		models[type]->Draw(rc);
	}
	const float ratio = m_hp / static_cast<float>(MAX_HP);
	m_barFill.SetScale(Vector3(ratio, 1, 1));
	m_barFill.SetPosition(Vector3(-400 + 400 * ratio, 460, 0));
	m_barFill.Update();
	m_barFill.SetMulColor(m_flash > 0 ? Vector4(1, 0.8f, 0.8f, 1) : Vector4(0.94f, 0.25f, 0.30f, 1));
	m_barBackground.Draw(rc);
	m_barFill.Draw(rc);
	m_name.Draw(rc);
}
