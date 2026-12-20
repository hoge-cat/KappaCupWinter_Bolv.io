#include "stdafx.h"
#include "ShapeBox.h"
#include <random>

namespace
{
	struct ShapeParameters
	{
		int hp;
		int experience;
		int bodyDamage;
		float radius;
		float scale;
		float height;
		Vector4 color;
	};

	// 通常図形の基礎値。報酬はスコアと経験値で共通。
	const ShapeParameters SHAPES[] = {{10, 10, 8, 48.0f, 1.6f, 48.0f, Vector4(0.98f, 0.81f, 0.30f, 1)},
	                                  {30, 25, 8, 40.0f, 1.0f, 60.0f, Vector4(0.96f, 0.31f, 0.31f, 1)},
	                                  {100, 130, 12, 52.0f, 1.0f, 60.0f, Vector4(0.32f, 0.51f, 0.94f, 1)},
	                                  {10, 15, 6, 18.0f, 0.45f, 60.0f, Vector4(0.88f, 0.36f, 0.63f, 1)},
	                                  {30, 30, 10, 26.0f, 0.65f, 60.0f, Vector4(0.88f, 0.36f, 0.63f, 1)},
	                                  {3000, 3000, 24, 130.0f, 2.50f, 150.0f, Vector4(0.32f, 0.51f, 0.94f, 1)}};
	static_assert(sizeof(SHAPES) / sizeof(SHAPES[0]) == static_cast<int>(ShapeBox::Type::Count),
	              "Shape parameters must match Type");

	const ShapeParameters& Parameters(ShapeBox::Type type)
	{
		return SHAPES[static_cast<int>(type)];
	}

	struct RareStats { int hp; int experience; };
	// Square、Triangle、Pentagonの順。形状・接触ダメージは通常種と共通。
	constexpr RareStats RARE_STATS[] = {{100, 1000}, {300, 2500}, {1000, 13000}};
}

void ShapeBox::SetType(Type type)
{
	if (static_cast<int>(type) < 0 || type >= Type::Count)
	{
		return;
	}
	m_type = type;
	m_rare = false;
	if (type == Type::Square || type == Type::Triangle || type == Type::Pentagon)
	{
		static std::mt19937 random(std::random_device{}());
		m_rare = std::uniform_int_distribution<int>(1, 10000)(random) == 1;
	}
	m_damageFreeTime = 0.0;
	m_crasherTarget = 0;
	m_hp = GetMaxHP();
	m_respawnTimer = 0.0f;
	m_pushVelocity = Vector3::Zero;
}

int ShapeBox::GetMaxHP() const
{
	return m_rare ? RARE_STATS[static_cast<int>(m_type)].hp : Parameters(m_type).hp;
}

int ShapeBox::GetExperienceReward() const
{
	return m_rare ? RARE_STATS[static_cast<int>(m_type)].experience : Parameters(m_type).experience;
}

int ShapeBox::GetBodyDamageValue() const
{
	return Parameters(m_type).bodyDamage;
}

float ShapeBox::GetCollisionRadius() const
{
	return Parameters(m_type).radius;
}

float ShapeBox::GetRenderScale() const
{
	return Parameters(m_type).scale;
}

float ShapeBox::GetHeight() const
{
	return Parameters(m_type).height;
}

Vector4 ShapeBox::GetColor() const
{
	return m_rare ? Vector4(0.36f, 0.87f, 0.19f, 1.0f) : Parameters(m_type).color;
}
