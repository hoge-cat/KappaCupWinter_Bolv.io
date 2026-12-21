#pragma once

// ユーザー設定はシーンをまたいで保持し、LocalAppDataに保存する。
/// <summary>
/// 音量と画面表示の設定を保存・読み込みする。
/// </summary>
class GameSettings
{
public:
	/// <summary>
	/// 保存されている設定を読み込む。
	/// </summary>
	static void Load();
	/// <summary>
	/// 現在の設定を保存する。
	/// </summary>
	static bool Save();
	/// <summary>
	/// 設定されている音量を取得する。
	/// </summary>
	/// <param name="channel">0:マスター、1:SE、2:BGM。</param>
	static int GetVolume(int channel); // 0:マスター 1:SE 2:BGM
	/// <summary>
	/// 音量を設定する。
	/// </summary>
	/// <param name="channel">0:マスター、1:SE、2:BGM。</param>
	/// <param name="percent">音量。0から100の範囲。</param>
	static void SetVolume(int channel, int percent);
	/// <summary>
	/// 設定した音量を音声へ反映する。
	/// </summary>
	static void ApplyAudio();
	/// <summary>
	/// フルスクリーン設定を取得する。
	/// </summary>
	static bool GetFullscreen();
	/// <summary>
	/// ウィンドウとフルスクリーンを切り替える。
	/// </summary>
	/// <param name="fullscreen">フルスクリーンにする場合はtrue。</param>
	static bool SetFullscreen(bool fullscreen);
	enum : int { MIN_SENSITIVITY = 50, MAX_SENSITIVITY = 200 };
	static int GetStickSensitivity();
	static void SetStickSensitivity(int percent);
	static int GetMouseSensitivity();
	static void SetMouseSensitivity(int percent);
	static bool GetControllerVibration();
	static void SetControllerVibration(bool enabled);
};
