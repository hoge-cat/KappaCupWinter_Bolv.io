#pragma once

/// <summary>
/// Sprayerの大小2砲身の発射間隔と、射撃・描画に共通の寸法を管理する。
/// </summary>
class SprayerShotPattern
{
public:
	struct Shots
	{
		bool large = false;
		bool smallShot = false;
	};

	// 寸法・散らばりは既存モデルに合わせたBolv.ioの調整値。
	static constexpr float LARGE_BARREL_WIDTH = 1.50f;
	static constexpr float MACHINE_GUN_BARREL_LENGTH = 0.95f;
	static constexpr float LARGE_BARREL_LENGTH = 1.04f;
	static constexpr float SMALL_BARREL_LENGTH = 1.23f;
	static constexpr float SMALL_BARREL_WIDTH = 0.55f;
	static constexpr float SMALL_BULLET_SIZE = 0.50f;

	/// <summary>
	/// 発射までの残り時間を進める。
	/// </summary>
	void Advance(float deltaTime);

	/// <summary>
	/// 発射できる砲身を取り出し、次の発射までの時間を設定する。
	/// </summary>
	Shots ConsumeShots(int reloadLevel);

	/// <summary>
	/// 別の戦車へ切り替わった際に発射状態を初期化する。
	/// </summary>
	void Reset();

	/// <summary>
	/// 基本戦車を基準にした大小の弾の威力倍率を取得する。
	/// </summary>
	static float GetDamageMultiplier(bool smallShot);

	/// <summary>
	/// 指定した砲身の発射間隔を秒で取得する。
	/// </summary>
	static float GetReloadInterval(bool smallShot, int reloadLevel);

	/// <summary>
	/// 弾が砲身先端のすぐ外に生成される位置の倍率を取得する。
	/// </summary>
	static float GetMuzzleDistanceMultiplier(bool smallShot);

	/// <summary>
	/// 照準から左右に散らばる角度の上限を取得する。
	/// </summary>
	static float GetSpreadDegrees(bool smallShot);

private:
	/// <summary>
	/// 通常のフレーム超過だけを次の発射へ引き継ぐ。
	/// </summary>
	static float NextReloadTime(float remaining, float interval);

	float m_largeRemaining = 0.0f;
	float m_smallRemaining = 0.0f;
	bool m_started = false;
};
