#pragma once

class GraphicsEngine;

// ウィンドウハンドル。
extern HWND g_hWnd;

// カーソル表示状態。
// true  = 表示
// false = 非表示
extern bool g_isCursorVisible;

// ゲームの初期化。
/// <summary>
/// プレイに必要なオブジェクトを生成する。
/// </summary>
void InitGame(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow, const TCHAR* appName);

// ウィンドウメッセージをディスパッチ。
// falseが返ってきたらゲーム終了。
/// <summary>
/// ウィンドウメッセージをゲームへ渡す。
/// </summary>
bool DispatchWindowMessage();
bool WasGameInputPressed(unsigned int key);
/// <summary>
/// ウィンドウとフルスクリーンを切り替える。
/// </summary>
bool SetGameFullscreen(bool fullscreen);
/// <summary>
/// 現在フルスクリーンか判定する。
/// </summary>
bool IsGameFullscreen();
