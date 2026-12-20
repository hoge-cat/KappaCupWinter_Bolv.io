#include "stdafx.h"
#include "EnemyLoadout.h"
#include "HunterEvolution.h"
#include "GunnerSettings.h"
#include "TrapperSettings.h"
#include "TankStatsFormula.h"
#include <array>

namespace
{
	using Class = PlayerEvolution;
}
const TwinEvolution::Pattern* EnemyLoadout::Find(PlayerEvolution::TankClass tankClass)
{
	if (const auto* pattern = TwinEvolution::Find(tankClass))
		return pattern;

	using Barrel = TwinEvolution::Barrel;
	using Pattern = TwinEvolution::Pattern;
	static constexpr Barrel triple[] = {{0, 0, 1, 1, 1}, {-35, 0, 1, 1, 1}, {35, 0, 1, 1, 1}};
	static constexpr Barrel quad[] = {{0, 0, 1, 1, 1}, {90, 0, 1, 1, 1}, {180, 0, 1, 1, 1}, {-90, 0, 1, 1, 1}};
	static constexpr Barrel twinFlank[] = {{0, -11, 1, 1, 1}, {0, 11, 1, 1, 1}, {180, 11, 1, 1, 1}, {180, -11, 1, 1, 1}};
	static constexpr Barrel assassin[] = {{0, 0, 1.62f, 0.82f, 1}};
	static constexpr Barrel ranger[] = {{0, 0, 1.75f, 0.82f, 1}};
	static constexpr Barrel destroyer[] = {{0, 0, 1, TankStatsFormula::DESTROYER_BARREL_WIDTH, TankStatsFormula::DESTROYER_BULLET_SIZE}};
	static constexpr Barrel annihilator[] = {{0, 0, 1.50f, 2.62f, TankStatsFormula::ANNIHILATOR_BULLET_SIZE}};
	static constexpr Barrel hunter[] = {{0, 0, 1.18f, 0.72f, 0.72f}, {0, 0, 1.02f, 1, 1}};
	static const auto makeCoaxial = [](const HunterEvolution::Pattern& source, Barrel* output)
	{
		for (int i = 0; i < source.count; ++i)
		{
			const auto& barrel = source.barrels[i];
			output[i] = {0, 0, barrel.length, barrel.width, barrel.bulletSize};
		}
	};
	static const auto predator = [&] { std::array<Barrel, 3> result{}; makeCoaxial(HunterEvolution::GetPredatorPattern(), result.data()); return result; }();
	static const auto streamliner = [&] { std::array<Barrel, 5> result{}; makeCoaxial(HunterEvolution::GetStreamlinerPattern(), result.data()); return result; }();
	static const auto gunner = []
	{
		std::array<Barrel, GunnerSettings::BARREL_COUNT> result{};
		for (int i = 0; i < GunnerSettings::BARREL_COUNT; ++i)
		{
			const auto& barrel = GunnerSettings::BARRELS[i];
			result[i] = {0, barrel.offset, barrel.length, barrel.width, GunnerSettings::BULLET_SIZE};
		}
		return result;
	}();
	static const Pattern triplePattern{triple, 3, 0.7f, 1, 0};
	static const Pattern quadPattern{quad, 4, 0.75f, 1, 0};
	static const Pattern twinFlankPattern{twinFlank, 4, 0.5f, 0.9f, 0};
	static const Pattern assassinPattern{assassin, 1, 1, 1, 0};
	static const Pattern rangerPattern{ranger, 1, 1, 1, 0};
	static const Pattern destroyerPattern{destroyer, 1, 6, 2, 0};
	static const Pattern annihilatorPattern{annihilator, 1, 6, 2, 0};
	static const Pattern hunterPattern{hunter, 2, 0.75f, 1, 0};
	static const Pattern predatorPattern{predator.data(), 3, 0.75f, 1, 0};
	static const Pattern streamlinerPattern{streamliner.data(), 5, 0.20f, 1, 0};
	static const Pattern gunnerPattern{gunner.data(), GunnerSettings::BARREL_COUNT, 0.225f, 0.5f, 0};
	static constexpr Barrel gunnerTrapper[] = {{0, -6, 1, 0.54f, 0.45f}, {0, 6, 1, 0.54f, 0.45f}};
	static constexpr Barrel skimmer[] = {{0, 0, 1.13f, 1.95f, TankStatsFormula::SKIMMER_BULLET_SCALE}};
	static constexpr Barrel rocketeer[] = {{0, 0, 1.12f, 1.70f, TankStatsFormula::ROCKETEER_BULLET_SCALE}};
	static constexpr Barrel propulsion[] = {
	    {0, 0, 1.06f, 1.08f, 1}, {-154, 0, 0.96f, 0.97f, 0.85f}, {154, 0, 0.96f, 0.97f, 0.85f},
	    {-132, 0, 0.87f, 0.78f, 0.85f}, {132, 0, 0.87f, 0.78f, 0.85f}};
	static const Pattern gunnerTrapperPattern{gunnerTrapper, 2, 0.5f, 1, 0};
	static const Pattern skimmerPattern{skimmer, 1, 3.0f, 2.0f, 0};
	static const Pattern rocketeerPattern{rocketeer, 1, 5.0f, 2.2f, 0};
	static const Pattern triAnglePattern{propulsion, 3, 1, 1, 0};
	static const Pattern boosterPattern{propulsion, 5, 1, 1, 0};
	switch (tankClass)
	{
	case Class::TriAngle: case Class::Fighter: return &triAnglePattern;
	case Class::Booster: return &boosterPattern;
	case Class::GunnerTrapper: return &gunnerTrapperPattern;
	case Class::AutoGunner: return &gunnerPattern;
	case Class::Skimmer: return &skimmerPattern;
	case Class::Rocketeer: return &rocketeerPattern;
	case Class::TripleShot: return &triplePattern;
	case Class::QuadTank: return &quadPattern;
	case Class::TwinFlank: return &twinFlankPattern;
	case Class::Assassin: case Class::Stalker: return &assassinPattern;
	case Class::Ranger: return &rangerPattern;
	case Class::Destroyer: case Class::Hybrid: return &destroyerPattern;
	case Class::Annihilator: return &annihilatorPattern;
	case Class::Hunter: return &hunterPattern;
	case Class::Predator: return &predatorPattern;
	case Class::Streamliner: return &streamlinerPattern;
	case Class::Gunner: return &gunnerPattern;
	default: return nullptr;
	}
}

bool EnemyLoadout::HasPrimaryGun(PlayerEvolution::TankClass tankClass)
{
	switch (tankClass)
	{
	case Class::Basic: case Class::Twin: case Class::Sniper: case Class::MachineGun:
	case Class::FlankGuard: case Class::Sprayer: return true;
	default: return Find(tankClass) != nullptr;
	}
}

float EnemyLoadout::Reload(PlayerEvolution::TankClass tankClass, int nextStep, int level, float basicInterval)
{
	if (TwinEvolution::Find(tankClass))
		return TwinEvolution::GetReloadInterval(tankClass, level);
	switch (tankClass)
	{
	case Class::Assassin: case Class::Ranger: case Class::Stalker: return TankStatsFormula::GetAssassinReloadInterval(level);
	case Class::Destroyer: case Class::Annihilator: case Class::Hybrid: case Class::Skimmer: case Class::Rocketeer: return TankStatsFormula::GetDestroyerReloadInterval(level) * (25.0f / 26.0f);
	case Class::Predator: case Class::Streamliner: return HunterEvolution::ShotInterval(tankClass, nextStep, level, basicInterval);
	case Class::Hunter:
	{
		constexpr int ticks[] = {38, 35, 32, 29, 27, 24, 22, 20};
		return nextStep == 0 ? 1.5f * ticks[level] / ticks[0] - 0.08f : 0.08f;
	}
	case Class::TwinFlank: return basicInterval * 0.5f;
	case Class::GunnerTrapper: return basicInterval / GunnerSettings::TRAPPER_BARREL_COUNT;
	case Class::Gunner: case Class::AutoGunner: return basicInterval / GunnerSettings::BARREL_COUNT;
	default: return basicInterval;
	}
}

float EnemyLoadout::BulletSpeedMultiplier(PlayerEvolution::TankClass tankClass)
{
	switch (tankClass)
	{
	case Class::Assassin: case Class::Ranger: case Class::Stalker: case Class::Hunter: case Class::Predator:
		return TankStatsFormula::GetSniperBulletSpeedMultiplier();
	case Class::Destroyer: case Class::Annihilator: case Class::Hybrid: case Class::Skimmer: return 0.7f;
	case Class::Rocketeer: return 0.62f;
	case Class::Streamliner: return 1.25f;
	case Class::Gunner: case Class::AutoGunner: return GunnerSettings::BULLET_SPEED_MULTIPLIER;
	default: return 1.0f;
	}
}