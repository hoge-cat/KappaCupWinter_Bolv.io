#pragma once

#include <vector>

/// <summary>
/// BGMと効果音の読み込み・再生を管理する。
/// </summary>
class AudioManager : public IGameObject
{
public:
	AudioManager() = default;
	~AudioManager();

	/// <summary>
	/// 初期化する。
	/// </summary>
	bool Start();
	/// <summary>
	/// 毎フレームの処理を更新する。
	/// </summary>
	void Update();

	/// <summary>
	/// プレイ中のBGMを再生する。
	/// </summary>
	void PlayGameBGM();
	/// <summary>
	/// タイトルのBGMを再生する。
	/// </summary>
	void PlayTitleBGM();
	/// <summary>
	/// 再生中のBGMを停止する。
	/// </summary>
	void StopBGM();

	/// <summary>
	/// 発射の効果音を再生する。
	/// </summary>
	void PlayShootSE();
	/// <summary>
	/// ダメージの効果音を再生する。
	/// </summary>
	void PlayDamageSE();
	/// <summary>
	/// 破壊の効果音を再生する。
	/// </summary>
	void PlayDestroySE();
	/// <summary>
	/// 進化の効果音を再生する。
	/// </summary>
	void PlayEvolveSE(bool afterSelection = false);
	/// <summary>
	/// ゲームオーバーの効果音を再生する。
	/// </summary>
	void PlayGameOverSE();
	/// <summary>
	/// レベルアップの効果音を再生する。
	/// </summary>
	void PlayLevelUpSE();
	/// <summary>
	/// 選択確定の効果音を再生する。
	/// </summary>
	static void PlaySelectSE();
	/// <summary>
	/// タイトルの弾の飛来の効果音を再生する。
	/// </summary>
	static void PlayTitleFlybySE();
	/// <summary>
	/// タイトルの煉瓦崩壊の効果音を再生する。
	/// </summary>
	static void PlayTitleBricksSE();
	/// <summary>
	/// 能力強化の効果音を再生する。
	/// </summary>
	void PlayUpgradeSE();

private:
	/// <summary>
	/// 指定した効果音を再生する。
	/// </summary>
	static void PlaySE(int bankId);

	// ループBGMだけを保持する。ワンショットSEはエンジンが自動削除する。
	SoundSource* m_bgm = nullptr;

	// 遅らせて再生する進化SEの残り時間。
	std::vector<float> m_evolveDelays;
	// 射撃SEの連続生成を抑える。
	float m_shootCooldown = 0.0f;
	static constexpr float SHOOT_SE_INTERVAL = 0.12f;
};
