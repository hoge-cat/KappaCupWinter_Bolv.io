#include "stdafx.h"
#include "PlayerProgress.h"
#include "AudioManager.h"
#include <cstdio>

int PlayerProgress::GetRequiredExperience() const
{
	if (m_level >= 45)
		return 0;
	return GetTotalExperienceForLevel(m_level + 1) - GetTotalExperienceForLevel(m_level);
}

int PlayerProgress::GetTotalExperienceForLevel(int level)
{
	// Wikiの通常モードの累計経験値。添字0がLv1、添字44がLv45。
	// 参考: https://diepio.fandom.com/wiki/Levels
	static const int TOTAL_EXPERIENCE[] = {
	    0,    4,    13,   28,   50,    78,    113,   157,   211,   275,   350,   437,   538,   655,   787,
	    938,  1109, 1301, 1516, 1757,  2026,  2325,  2658,  3026,  3433,  3883,  4379,  4925,  5525,  6184,
	    6907, 7698, 8537, 9426, 10368, 11367, 12426, 13549, 14739, 16000, 17337, 18754, 20256, 21849, 23536};
	static_assert(sizeof(TOTAL_EXPERIENCE) / sizeof(TOTAL_EXPERIENCE[0]) == 45,
	              "Expected cumulative experience for levels 1 through 45.");
	if (level < 1)
		level = 1;
	if (level > 45)
		level = 45;
	return TOTAL_EXPERIENCE[level - 1];
}

int PlayerProgress::GetTankKillReward(int score)
{
	// Wikiの撃破報酬上限。レベル到達表の23,536とは1点異なる。
	// 参考: https://diepio.fandom.com/wiki/Levels#Trivia
	if (score <= 0)
		return 0;
	return score > 23537 ? 23537 : score;
}

bool PlayerProgress::ShouldGiveUpgradePoint(int level) const
{
	// Diep.io風。
	// Lv2～Lv28までは毎レベル1ポイント。
	if (level >= 2 && level <= 28)
	{
		return true;
	}

	// Lv30以降は
	// Lv30
	// Lv33
	// Lv36
	// Lv39
	// Lv42
	// Lv45
	// で1ポイント。
	if (level >= 30 && level <= 45 && (level - 30) % 3 == 0)
	{
		return true;
	}

	return false;
}

void PlayerProgress::AddExperience(int amount)
{
	// 0以下の経験値は無視。
	if (amount <= 0)
	{
		return;
	}

	// 累計経験値。
	m_totalExperience += amount;

	// Lv45ならこれ以上レベルアップしない。
	if (m_level >= 45)
	{
		return;
	}

	// 現在の経験値に追加。
	m_currentExperience += amount;

	// 一気に大量の経験値を獲得した場合でも
	// 複数レベル上がれるようにする。
	const int previousLevel = m_level;

	while (m_level < 45)
	{
		const int requiredExperience = GetRequiredExperience();

		// 必要経験値に届いていなければ終了。
		if (m_currentExperience < requiredExperience)
		{
			break;
		}

		// 必要経験値を引く。
		// 例：
		// 17 / 10
		// ↓
		// レベルアップ後
		// 7 EXP
		// が残る。
		m_currentExperience -= requiredExperience;

		// レベルアップ。
		++m_level;

		// 強化ポイントをもらえるレベルなら加算。
		if (ShouldGiveUpgradePoint(m_level))
		{
			++m_upgradePoints;
		}

		// デバッグ表示。
		char message[128];

		sprintf_s(message, "Level Up! Lv.%d Points:%d\n", m_level, m_upgradePoints);

		OutputDebugStringA(message);
	}

	if (m_level > previousLevel)
	{
		if (auto* audio = FindGO<AudioManager>("audioManager"))
		{
			audio->PlayLevelUpSE();
		}
	}

	// 最大レベルに到達。
	if (m_level >= 45)
	{
		m_currentExperience = 0;

		OutputDebugStringA("MAX LEVEL Lv.45\n");

		return;
	}

	// 現在の状態をデバッグ表示。
	char message[128];

	sprintf_s(message, "Lv.%d EXP:%d/%d Points:%d\n", m_level, m_currentExperience, GetRequiredExperience(),
	          m_upgradePoints);

	OutputDebugStringA(message);
}