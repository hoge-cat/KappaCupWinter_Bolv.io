#include "stdafx.h"
#include "AudioManager.h"

namespace
{
	constexpr int BGM_GAME = 0;
	constexpr int BGM_TITLE = 1;
	constexpr int SE_DAMAGE = 2;
	constexpr int SE_DESTROY = 3;
	constexpr int SE_EVOLVE = 4;
	constexpr int SE_GAMEOVER = 5;
	constexpr int SE_LEVELUP = 6;
	constexpr int SE_SELECT = 7;
	constexpr int SE_SHOOT = 8;
	constexpr int SE_UPGRADE = 9;
	constexpr int SE_BOSS_WARNING = 12;
	constexpr int SE_BOSS_ARRIVAL = 13;
	constexpr int SE_BOSS_BREAK = 14;
	constexpr int SE_CLEAR_RESULT = 15;
	constexpr int SE_BOSS_TURRET_BURST = 16;
	constexpr int SE_BOSS_FINAL_BLAST = 17;

	constexpr float BGM_VOLUME = 0.30f;
	constexpr float SHOOT_SE_VOLUME = 0.40f;
} // namespace

AudioManager::~AudioManager()
{
	StopBGM();
	// ワンショットSEはSoundSource自身が再生終了後に削除する。
}

bool AudioManager::Start()
{
	g_soundEngine->ResistWaveFileBank(BGM_GAME, "Assets/sound/bgm_game.wav");
	g_soundEngine->ResistWaveFileBank(BGM_TITLE, "Assets/sound/bgm_title.wav");
	g_soundEngine->ResistWaveFileBank(SE_DAMAGE, "Assets/sound/se_damage.wav");
	g_soundEngine->ResistWaveFileBank(SE_DESTROY, "Assets/sound/se_destroy.wav");
	g_soundEngine->ResistWaveFileBank(SE_EVOLVE, "Assets/sound/se_evolve.wav");
	g_soundEngine->ResistWaveFileBank(SE_GAMEOVER, "Assets/sound/se_gameover.wav");
	g_soundEngine->ResistWaveFileBank(SE_LEVELUP, "Assets/sound/se_levelup.wav");
	g_soundEngine->ResistWaveFileBank(SE_SELECT, "Assets/sound/se_select.wav");
	g_soundEngine->ResistWaveFileBank(SE_SHOOT, "Assets/sound/se_shoot.wav");
	g_soundEngine->ResistWaveFileBank(SE_UPGRADE, "Assets/sound/se_upgrade.wav");

	// BGMはロード完了後にGame側から再生する。
	return true;
}

void AudioManager::Update()
{
	for (auto it = m_evolveDelays.begin(); it != m_evolveDelays.end();)
	{
		*it -= g_gameTime->GetFrameDeltaTime();
		if (*it <= 0.0f)
		{
			PlaySE(SE_EVOLVE);
			it = m_evolveDelays.erase(it);
		}
		else
		{
			++it;
		}
	}

}

void AudioManager::PlayGameBGM()
{
	StopBGM();
	m_bgm = NewGO<SoundSource>(0);
	if (m_bgm != nullptr)
	{
		m_bgm->Init(BGM_GAME);
		m_bgm->SetCategory(SoundSource::Category::BGM);
		m_bgm->SetVolume(BGM_VOLUME);
		m_bgm->Play(true);
	}
}

void AudioManager::PlayTitleBGM()
{
	// Title playback can begin before the engine invokes Start().
	g_soundEngine->ResistWaveFileBank(BGM_TITLE, "Assets/sound/bgm_title.wav");
	StopBGM();
	m_bgm = NewGO<SoundSource>(0);
	if (m_bgm != nullptr)
	{
		m_bgm->Init(BGM_TITLE);
		m_bgm->SetCategory(SoundSource::Category::BGM);
		m_bgm->SetVolume(BGM_VOLUME);
		m_bgm->Play(true);
	}
}

void AudioManager::StopBGM()
{
	if (m_bgm != nullptr)
	{
		m_bgm->Stop();
		DeleteGO(m_bgm);
		m_bgm = nullptr;
	}
}

void AudioManager::PlaySE(int bankId)
{
	// ワンショットSEのポインタは保持しない。
	// 再生終了後のDeleteGOはSoundSourceが行う。
	SoundSource* se = NewGO<SoundSource>(0);
	if (se == nullptr)
	{
		return;
	}
	se->Init(bankId);
	if (bankId == SE_SHOOT)
	{
		se->SetVolume(SHOOT_SE_VOLUME);
	}
	se->Play(false);
}

void AudioManager::PlayShootSE()
{
	PlaySE(SE_SHOOT);
}

void AudioManager::PlayDamageSE()
{
	PlaySE(SE_DAMAGE);
}

void AudioManager::PlayDestroySE()
{
	PlaySE(SE_DESTROY);
}

void AudioManager::PlayEvolveSE(bool afterSelection)
{
	// Keep evolution audio after the selection cue without delaying gameplay.
	if (afterSelection)
	{
		const auto wave = g_soundEngine->GetWaveFileBank().FindWaveFile(SE_SELECT);
		if (wave && wave->GetFormat() && wave->GetFormat()->nAvgBytesPerSec > 0)
		{
			m_evolveDelays.push_back(static_cast<float>(wave->GetSize()) / wave->GetFormat()->nAvgBytesPerSec);
			return;
		}
	}
	PlaySE(SE_EVOLVE);
}

void AudioManager::PlayGameOverSE()
{
	PlaySE(SE_GAMEOVER);
}

void AudioManager::PlayLevelUpSE()
{
	PlaySE(SE_LEVELUP);
}

void AudioManager::PlaySelectSE()
{
	// Selection can be confirmed before a scene AudioManager exists.
	g_soundEngine->ResistWaveFileBank(SE_SELECT, "Assets/sound/se_select.wav");
	PlaySE(SE_SELECT);
}

bool AudioManager::PlayOptionalSE(int bankId, const char* path)
{
	const DWORD attributes = GetFileAttributesA(path);
	if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY))
		return false;

	g_soundEngine->ResistWaveFileBank(bankId, path);
	if (!g_soundEngine->GetWaveFileBank().FindWaveFile(bankId))
		return false;

	PlaySE(bankId);
	return true;
}

void AudioManager::PlayBossWarningSE()
{
	if (!PlayOptionalSE(SE_BOSS_WARNING, "Assets/sound/se_boss_warning.wav"))
		PlaySelectSE();
}

void AudioManager::PlayBossArrivalSE()
{
	PlayOptionalSE(SE_BOSS_ARRIVAL, "Assets/sound/se_boss_arrival.wav");
}

void AudioManager::PlayBossBreakSE()
{
	PlayOptionalSE(SE_BOSS_BREAK, "Assets/sound/se_boss_break.wav");
}

void AudioManager::PlayBossTurretBurstSE()
{
	PlayOptionalSE(SE_BOSS_TURRET_BURST, "Assets/sound/se_boss_turret_burst.wav");
}

void AudioManager::PlayBossFinalBlastSE()
{
	if (!PlayOptionalSE(SE_BOSS_FINAL_BLAST, "Assets/sound/se_boss_final_blast.wav"))
		PlaySE(SE_DESTROY);
}

void AudioManager::PlayClearResultSE()
{
	PlayOptionalSE(SE_CLEAR_RESULT, "Assets/sound/se_clear_result.wav");
}

void AudioManager::PlayUpgradeSE()
{
	PlaySE(SE_UPGRADE);
}

void AudioManager::PlayTitleFlybySE()
{
	// Optional assets: do not register a missing file with the sound engine.
	const char* path = "Assets/sound/se_title_flyby.wav";
	const DWORD attributes = GetFileAttributesA(path);
	if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY))
	{
		return;
	}
	constexpr int bank = 10;
	g_soundEngine->ResistWaveFileBank(bank, path);
	PlaySE(bank);
}

void AudioManager::PlayTitleBricksSE()
{
	const char* path = "Assets/sound/se_title_bricks.wav";
	const DWORD attributes = GetFileAttributesA(path);
	if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY))
	{
		return;
	}
	constexpr int bank = 11;
	g_soundEngine->ResistWaveFileBank(bank, path);
	PlaySE(bank);
}