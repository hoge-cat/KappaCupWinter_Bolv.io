#pragma once

/// <summary>
/// プレイヤーのスコアを管理する。
/// </summary>
class PlayerScore
{
public:
	/// <summary>
	/// スコアを加算する。
	/// </summary>
	/// <param name="amount">加算するスコア。</param>
	void AddScore(int amount);

	/// <summary>
	/// スコアを取得する。
	/// </summary>
	int GetScore() const
	{
		return m_score;
	}

private:
	int m_score = 0;
};