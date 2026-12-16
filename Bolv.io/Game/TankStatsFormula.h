#pragma once

/// <summary>
/// 戦車の能力値と強化による変化を計算する。
/// </summary>
class TankStatsFormula
{
public:
	/// <summary>
	/// Trapperの威力を、小数を保持して取得する。
	/// </summary>
	static float GetTrapperDamage(int bulletDamageLevel);

	// Flank Guardの後方砲身は短い。弾性能は前方と同じ。
	static constexpr float FLANK_GUARD_REAR_LENGTH = 0.82f;
	static constexpr float TRI_ANGLE_FRONT_LENGTH = 1.06f;
	static constexpr float TRI_ANGLE_FRONT_WIDTH = 1.08f;
	static constexpr float TRI_ANGLE_REAR_LENGTH = 0.96f;
	static constexpr float TRI_ANGLE_REAR_WIDTH = 0.97f;
	static constexpr float TRI_ANGLE_REAR_ANGLE = 154.0f;
	static constexpr float BOOSTER_OUTER_REAR_ANGLE = 132.0f;
	static constexpr float BOOSTER_OUTER_REAR_LENGTH = 0.87f;
	static constexpr float BOOSTER_OUTER_REAR_WIDTH = 0.78f;
	static constexpr float FIGHTER_SIDE_ANGLE = 90.0f;
	static constexpr float FIGHTER_SIDE_LENGTH = 0.96f;
	static constexpr float FIGHTER_SIDE_WIDTH = 0.97f;

	static constexpr float ROCKETEER_MUZZLE = 55.0f;
	static constexpr float ROCKETEER_BULLET_SCALE = 2.35f;
	static constexpr float ROCKETEER_NOZZLE_TIP = 9.5f;
	static constexpr float SKIMMER_OUTER_WIDTH = 1.95f;
	static constexpr float SKIMMER_OUTER_LENGTH = 1.0f;
	static constexpr float SKIMMER_INNER_WIDTH = 1.65f;
	static constexpr float SKIMMER_INNER_LENGTH = 1.13f;
	static constexpr float SKIMMER_BULLET_SCALE = 10.0f * SKIMMER_INNER_WIDTH / 6.0f;
	static constexpr float SKIMMER_PROJECTILE_BARREL_WIDTH = 0.31f;
	static constexpr float SKIMMER_PROJECTILE_BARREL_LENGTH = 0.19f;

	static constexpr float DESTROYER_BARREL_WIDTH = 2.20f;
	// TankBarrel.tkm の砲口半径10と Bullet.tkm の半径6から、砲口に合う弾の倍率を求める。
	static constexpr float DESTROYER_BULLET_SIZE = 10.0f * DESTROYER_BARREL_WIDTH / 6.0f;

	// Wikiの弾径は車体の約96.6%。車体モデル半径は30、基本弾モデル半径は6。
	static constexpr float ANNIHILATOR_BULLET_SIZE = 30.0f * 0.966f / 6.0f;
	static constexpr float ANNIHILATOR_BARREL_WIDTH = 2.62f;
	static constexpr float ANNIHILATOR_BARREL_LENGTH = 1.50f;
	// 長くした分だけ根元側に移動し、砲口は車体中心から50の位置に保つ。
	static constexpr float ANNIHILATOR_BARREL_SETBACK = 25.0f;
	// コミュニティ実測表の弾速と、同表のDestroyerに対する反動比。
	static constexpr float ANNIHILATOR_BULLET_SPEED_MULTIPLIER = 0.75f;
	static constexpr float ANNIHILATOR_RECOIL_MULTIPLIER = 17.0f / 15.0f;

	/// <summary>
	/// Destroyerの強化段階ごとの発射間隔を秒で取得する。
	/// </summary>
	static float GetDestroyerReloadInterval(int reloadLevel);

	// Wiki掲載の連射表。プレイヤーと敵で同じ強化段階の間隔を使う。
	/// <summary>
	/// Sniperの発射間隔を取得する。
	/// </summary>
	/// <param name="reloadLevel">連射の強化段階。0から7の範囲へ補正する。</param>
	static float GetSniperReloadInterval(int reloadLevel);
	/// <summary>
	/// Assassinの発射間隔を取得する。
	/// </summary>
	/// <param name="reloadLevel">連射の強化段階。0から7の範囲へ補正する。</param>
	static float GetAssassinReloadInterval(int reloadLevel);
	/// <summary>
	/// Sniperの弾速の倍率を取得する。
	/// </summary>
	static float GetSniperBulletSpeedMultiplier();
	/// <summary>
	/// Machine Gunの発射間隔を取得する。
	/// </summary>
	/// <param name="reloadLevel">連射の強化段階。0から7の範囲へ補正する。</param>
	static float GetMachineGunReloadInterval(int reloadLevel);
	/// <summary>
	/// Machine Gunの弾の威力の倍率を取得する。
	/// </summary>
	static float GetMachineGunBulletDamageMultiplier();

	// Max Health
	// Diep.io:
	// 50 + 2 * (Level - 1)
	// + 20 * MaxHealthLevel
	/// <summary>
	/// 最大HPを取得する。
	/// </summary>
	static int GetMaxHealth(int currentLevel, int maxHealthLevel);

	// Health Regen
	// 正確な内部式が確認できないため
	// 現在のBolv.io式を共通化。
	/// <summary>
	/// 1秒あたりのHP回復量を取得する。
	/// </summary>
	static float GetHealthRegenPerSecond(int maxHP, int healthRegenLevel);

	/// <summary>
	/// 戦車に対する体当たりの威力を取得する。
	/// </summary>
	static int GetBodyDamageVsTank(int bodyDamageLevel, int bonusLevels = 0);

	/// <summary>
	/// 図形に対する体当たりの威力を取得する。
	/// </summary>
	static int GetBodyDamageVsShape(int bodyDamageLevel, int bonusLevels = 0);

	/// <summary>
	/// 弾に対する体当たりの威力を取得する。
	/// </summary>
	static int GetBodyDamageVsProjectile(int bodyDamageLevel, int bonusLevels = 0);

	// Bullet Damage
	// Diep.io Basic:
	// Tank / Shape / Droneに対して
	// 7 + 3 * Level
	// Lv0 = 7
	// Lv7 = 28
	/// <summary>
	/// 弾の威力を取得する。
	/// </summary>
	static int GetBulletDamage(int bulletDamageLevel, int maxLevel = 7);

	// Bullet Speed
	// 正確な本家内部式は未確認。
	// 本家の
	// 「最初の5ptが有効、
	//   6～7ptは伸びが小さめ」
	// という傾向をBolv.ioへ換算。
	/// <summary>
	/// 弾速を取得する。
	/// </summary>
	static float GetBulletSpeed(int bulletSpeedLevel, int maxLevel = 7);

	// Bullet Penetration
	// Diep.io Basic Bullet Health:
	// 2 + 1.5 * Level
	// Lv0 = 2.0
	// Lv1 = 3.5
	// Lv2 = 5.0
	// ...
	// Lv7 = 12.5
	// Bolv.ioでは整数耐久値を使用するため
	// 100倍して扱う。
	// Lv0 = 200
	// Lv1 = 350
	// ...
	// Lv7 = 1250
	/// <summary>
	/// 弾の貫通力を取得する。
	/// </summary>
	static int GetBulletPenetration(int bulletPenetrationLevel, int maxLevel = 7);

	// Bullet同士のCollision Damage
	// Diep.ioではBullet Damageが
	// Bullet / Trapへ与えるDamageは
	// 通常の25%。
	// Basic:
	// 通常Damage
	// 7 + 3 * Level
	// Projectile Damage
	// (7 + 3 * Level) * 0.25
	// Lv0 = 1.75
	// Lv1 = 2.50
	// Lv2 = 3.25
	// ...
	// Lv7 = 7.00
	// Bolv.ioではBullet HPと同じ
	// 100倍スケールを使用。
	// Lv0 = 175
	// Lv1 = 250
	// ...
	// Lv7 = 700
	/// <summary>
	/// 弾同士の衝突威力を取得する。
	/// </summary>
	static int GetBulletCollisionDamage(int bulletDamageLevel);

	// Reload
	// Diep.io Basic:
	// 15tick - 1tick * Level
	// 1tick ≒ 0.04秒
	// Lv0 = 0.60秒
	// Lv7 = 0.32秒
	/// <summary>
	/// 発射間隔を取得する。
	/// </summary>
	static float GetReloadInterval(int reloadLevel, int maxLevel = 7);

	// Movement Speed強化
	// 測定値に近い
	// 1ptごと約1.07倍。
	/// <summary>
	/// 移動速度強化の倍率を取得する。
	/// </summary>
	static float GetMovementSpeedStatMultiplier(int movementSpeedLevel);

	// レベルによる移動速度低下
	// 本家ではLv上昇に伴い低下することは確認済み。
	// 正確な内部式は未確認なのでBolv.io近似。
	/// <summary>
	/// レベルに応じた移動速度の倍率を取得する。
	/// </summary>
	static float GetLevelMovementMultiplier(int currentLevel);

	// 最終Movement倍率
	/// <summary>
	/// 移動速度の倍率を取得する。
	/// </summary>
	static float GetMovementSpeedMultiplier(int currentLevel, int movementSpeedLevel);

	// Level Scale
	// 1Lvごとに1%拡大。
	/// <summary>
	/// レベルに応じた拡大率を取得する。
	/// </summary>
	static float GetLevelScale(int currentLevel);

private:
	/// <summary>
	/// 強化段階を有効な範囲に収める。
	/// </summary>
	static int ClampStatLevel(int level, int maxLevel);

	/// <summary>
	/// プレイヤーレベルを有効な範囲に収める。
	/// </summary>
	static int ClampPlayerLevel(int level);
};
