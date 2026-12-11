#include "stdafx.h"
#include "TankWeapon.h"
#include "TwinEvolution.h"

void TankWeapon::FireTwinEvolution(const Vector3& position, const Vector3& direction,
                                   PlayerEvolution::TankClass tankClass)
{
	const auto* pattern = TwinEvolution::Find(tankClass);
	if (pattern == nullptr)
		return;
	if (tankClass == PlayerEvolution::Triplet)
	{
		// 中央・左右の順に、同じ発射間隔で切り替える。
		const auto& barrel = pattern->barrels[m_tripletStep];
		Fire(position, direction, barrel.sideOffset, barrel.angle, barrel.bulletSize, barrel.length);
		m_tripletStep = (m_tripletStep + 1) % 3;
		return;
	}
	if (tankClass == PlayerEvolution::OctoTank)
	{
		// 対向する4本を同時発射する。次は45度ずれた4本を使う。
		const int first = m_octoDiagonalNext ? 1 : 0;
		for (int i = first; i < pattern->count; i += 2)
		{
			const auto& barrel = pattern->barrels[i];
			Fire(position, direction, barrel.sideOffset, barrel.angle, barrel.bulletSize, barrel.length);
		}
		m_octoDiagonalNext = !m_octoDiagonalNext;
		return;
	}
	if (tankClass == PlayerEvolution::TripleTwin)
	{
		// 3方向へ1発ずつ撃ち、次は各組の反対側の砲身を使う。
		const int first = m_tripleTwinRightNext ? 1 : 0;
		for (int i = first; i < pattern->count; i += 2)
		{
			const auto& barrel = pattern->barrels[i];
			Fire(position, direction, barrel.sideOffset, barrel.angle, barrel.bulletSize, barrel.length);
		}
		m_tripleTwinRightNext = !m_tripleTwinRightNext;
		return;
	}
	// Penta・Spreadは2020年以降の仕様に合わせ、全砲身から同時発射する。
	for (int i = 0; i < pattern->count; ++i)
	{
		const auto& barrel = pattern->barrels[i];
		const float damage = tankClass == PlayerEvolution::SpreadShot && i != 0 ? 0.55f : 1.0f;
		Fire(position, direction, barrel.sideOffset, barrel.angle, barrel.bulletSize, barrel.length, damage);
	}
}
