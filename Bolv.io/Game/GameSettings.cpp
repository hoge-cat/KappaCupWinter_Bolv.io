#include "stdafx.h"
#include "GameSettings.h"
#include "system/system.h"
#include <string>

namespace
{
	int volumes[] = {100, 100, 100};
	bool fullscreen = true;
	int stickDeadZones[] = {18, 18};
	bool autoFire = false;
	bool controllerVibration = false;
	const wchar_t* STICK_KEYS[] = {L"LeftDeadZone", L"RightDeadZone"};
	std::wstring settingsPath;

	int ClampPercent(int value)
	{
		return value < 0 ? 0 : (value > 100 ? 100 : value);
	}

	const wchar_t* VOLUME_KEYS[] = {L"Master", L"SE", L"BGM"};
} // namespace

void GameSettings::Load()
{
	wchar_t localAppData[32768] = {};
	const DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", localAppData, 32768);
	if (length == 0 || length >= 32768)
	{
		return;
	}
	const std::wstring directory = std::wstring(localAppData) + L"\\Bolv.io";
	if (!CreateDirectoryW(directory.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
	{
		return;
	}
	settingsPath = directory + L"\\settings.ini";
	for (int i = 0; i < 3; ++i)
	{
		volumes[i] =
		    ClampPercent(static_cast<int>(GetPrivateProfileIntW(L"Audio", VOLUME_KEYS[i], 100, settingsPath.c_str())));
	}
	fullscreen = GetPrivateProfileIntW(L"Display", L"Fullscreen", 1, settingsPath.c_str()) != 0;
	for (int i = 0; i < 2; ++i)
	{
		const UINT value = GetPrivateProfileIntW(L"Controller", STICK_KEYS[i], 18, settingsPath.c_str());
		stickDeadZones[i] = value <= 50 ? static_cast<int>(value) : 18;
	}
	autoFire = GetPrivateProfileIntW(L"Controller", L"AutoFire", 0, settingsPath.c_str()) != 0;
	controllerVibration = GetPrivateProfileIntW(L"Controller", L"Vibration", 0, settingsPath.c_str()) != 0;
}

bool GameSettings::Save()
{
	if (settingsPath.empty())
	{
		return false;
	}
	bool success = true;
	for (int i = 0; i < 3; ++i)
	{
		const std::wstring value = std::to_wstring(volumes[i]);
		if (!WritePrivateProfileStringW(L"Audio", VOLUME_KEYS[i], value.c_str(), settingsPath.c_str()))
		{
			success = false;
		}
	}
	if (!WritePrivateProfileStringW(L"Display", L"Fullscreen", fullscreen ? L"1" : L"0", settingsPath.c_str()))
	{
		success = false;
	}
	for (int i = 0; i < 2; ++i)
	{
		const auto value = std::to_wstring(stickDeadZones[i]);
		success = WritePrivateProfileStringW(L"Controller", STICK_KEYS[i], value.c_str(), settingsPath.c_str()) && success;
	}
	success = WritePrivateProfileStringW(L"Controller", L"AutoFire", autoFire ? L"1" : L"0", settingsPath.c_str()) && success;
	success = WritePrivateProfileStringW(L"Controller", L"Vibration", controllerVibration ? L"1" : L"0", settingsPath.c_str()) && success;
	return success;
}

int GameSettings::GetVolume(int channel)
{
	return channel >= 0 && channel < 3 ? volumes[channel] : 0;
}

void GameSettings::SetVolume(int channel, int percent)
{
	if (channel < 0 || channel >= 3)
	{
		return;
	}
	const int value = ClampPercent(percent);
	if (volumes[channel] == value)
	{
		return;
	}
	volumes[channel] = value;
	ApplyAudio();
}

void GameSettings::ApplyAudio()
{
	SoundSource::SetMixVolumes(volumes[0] / 100.0f, volumes[1] / 100.0f, volumes[2] / 100.0f);
}

bool GameSettings::GetFullscreen()
{
	return fullscreen;
}

bool GameSettings::SetFullscreen(bool value)
{
	if (!SetGameFullscreen(value))
	{
		return false;
	}
	fullscreen = value;
	return true;
}

int GameSettings::GetStickDeadZone(bool rightStick)
{
	return stickDeadZones[rightStick];
}

void GameSettings::SetStickDeadZone(bool rightStick, int percent)
{
	stickDeadZones[rightStick] = percent < 0 ? 0 : (percent > 50 ? 50 : percent);
}

bool GameSettings::GetAutoFire() { return autoFire; }
void GameSettings::SetAutoFire(bool enabled) { autoFire = enabled; }
bool GameSettings::GetControllerVibration() { return controllerVibration; }
void GameSettings::SetControllerVibration(bool enabled) { controllerVibration = enabled; }
