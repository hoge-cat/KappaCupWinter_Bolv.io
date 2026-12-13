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

	// 砲身の太さは3D用の調整値。弾の直径は基本戦車の2倍。
	// Flank Guardの後方砲身は短い。弾性能は前方と同じ。
	static constexpr float FLANK_GUARD_REAR_LENGTH = 0.82f;

	static constexpr float DESTROYER_BARREL_WIDTH = 2.20f;
	static constexpr float DESTROYER_BULLET_SIZE = 2.0f;

	// Wikiの弾径は車体の約96.6%。車体モデル半径は30、基本弾モデル半径は6。
	static constexpr float ANNIHILATOR_BULLET_SIZE = 30.0f * 0.966f / 6.0f;
	static constexpr float ANNIHILATOR_BARREL_WIDTH = 2.82f;
	static constexpr float ANNIHILATOR_BARREL_HEIGHT = 2.35f;
	static constexpr float ANNIHILATOR_BARREL_DROP = 6.5f;
	// 砲身の根元を車体中心付近まで入れ、砲口を中心から55の位置に置く。
	static constexpr float ANNIHILATOR_BARREL_LENGTH = 1.78f;
	static constexpr float ANNIHILATOR_BARREL_SETBACK = 34.0f;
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
	static int GetBodyDamageVsTank(int bodyDamageLevel);

	/// <summary>
	/// 図形に対する体当たりの威力を取得する。
	/// </summary>
	static int GetBodyDamageVsShape(int bodyDamageLevel);

	/// <summary>
	/// 弾に対する体当たりの威力を取得する。
	/// </summary>
	static int GetBodyDamageVsProjectile(int bodyDamageLevel);

	// Bullet Damage
	// Diep.io Basic:
	// Tank / Shape / Droneに対して
	// 7 + 3 * Level
	// Lv0 = 7
	// Lv7 = 28
	/// <summary>
	/// 弾の威力を取得する。
	/// </summary>
	static int GetBulletDamage(int bulletDamageLevel);

	// Bullet Speed
	// 正確な本家内部式は未確認。
	// 本家の
	// 「最初の5ptが有効、
	//   6～7ptは伸びが小さめ」
	// という傾向をBolv.ioへ換算。
	/// <summary>
	/// 弾速を取得する。
	/// </summary>
	static float GetBulletSpeed(int bulletSpeedLevel);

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
	static int GetBulletPenetration(int bulletPenetrationLevel);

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
	static float GetReloadInterval(int reloadLevel);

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
