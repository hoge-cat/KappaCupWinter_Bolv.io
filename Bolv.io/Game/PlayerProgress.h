#pragma once

/// <summary>
/// プレイヤーの経験値・レベル・強化ポイントを管理する。
/// </summary>
class PlayerProgress
{
public:
	/// <summary>指定レベルへ到達するための累計経験値を取得する。</summary>
	static int GetTotalExperienceForLevel(int level);
	/// <summary>倒した戦車のスコアから、上限付きの撃破報酬を取得する。</summary>
	static int GetTankKillReward(int score);
	// 経験値
	/// <summary>
	/// 経験値を加算し、レベルアップを判定する。
	/// </summary>
	/// <param name="amount">獲得した経験値。</param>
	void AddExperience(int amount);

	// 現在レベル
	/// <summary>
	/// 現在のレベルを取得する。
	/// </summary>
	int GetLevel() const
	{
		return m_level;
	}

	// 現在レベル内の経験値
	/// <summary>
	/// 現在のレベルで獲得した経験値を取得する。
	/// </summary>
	int GetCurrentExperience() const
	{
		return m_currentExperience;
	}

	// 累計経験値
	/// <summary>
	/// 累計経験値を取得する。
	/// </summary>
	int GetTotalExperience() const
	{
		return m_totalExperience;
	}

	// 次レベルまでの必要経験値
	/// <summary>
	/// 次のレベルまでに必要な経験値を取得する。
	/// </summary>
	int GetRequiredExperience() const;

	// 現在使える強化ポイント
	/// <summary>
	/// 残りの強化ポイントを取得する。
	/// </summary>
	int GetUpgradePoints() const
	{
		return m_upgradePoints;
	}

	// 強化ポイントを1消費
	/// <summary>
	/// 強化ポイントを消費する。
	/// </summary>
	bool UseUpgradePoint()
	{
		if (m_upgradePoints <= 0)
		{
			return false;
		}

		--m_upgradePoints;

		return true;
	}

	// 強化ポイントを返却・追加
	// Smasher進化時の
	// 弾系ステータス返却などに使用。
	/// <summary>
	/// 強化ポイントを加算する。
	/// </summary>
	void AddUpgradePoints(int amount)
	{
		if (amount <= 0)
		{
			return;
		}

		m_upgradePoints += amount;
	}

private:
	// このレベルで
	// 強化ポイントを獲得するか。
	/// <summary>
	/// 指定したレベルで強化ポイントを与えるか判定する。
	/// </summary>
	bool ShouldGiveUpgradePoint(int level) const;

private:
	int m_level = 1;

	int m_currentExperience = 0;

	int m_totalExperience = 0;

	int m_upgradePoints = 0;
};