
#include "stdafx.h"
#include "system/system.h"

#include <InitGUID.h>
#include <dxgidebug.h>

#include "Game.h"

#include "RetryController.h"
#include "GameSettings.h"
#include "ControllerInput.h"

void ReportLiveObjects()
{
	IDXGIDebug* pDxgiDebug;

	typedef HRESULT(__stdcall * fPtr)(const IID&, void**);
	HMODULE hDll = GetModuleHandleW(L"dxgidebug.dll");
	fPtr DXGIGetDebugInterface = (fPtr)GetProcAddress(hDll, "DXGIGetDebugInterface");

	DXGIGetDebugInterface(__uuidof(IDXGIDebug), (void**)&pDxgiDebug);

	// 出力。
	pDxgiDebug->ReportLiveObjects(DXGI_DEBUG_D3D12, DXGI_DEBUG_RLO_DETAIL);
}

///////////////////////////////////////////////////////////////////
// ウィンドウプログラムのメイン関数。
///////////////////////////////////////////////////////////////////
int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow)
{
	// DPIスケーリングによる解像度のずれを防ぐ。
	SetProcessDPIAware();

	// ゲームの初期化。
	InitGame(hInstance, hPrevInstance, lpCmdLine, nCmdShow, TEXT("Game"));

	//////////////////////////////////////
	// ここから初期化を行うコードを記述する。
	//////////////////////////////////////

	RetryController retryController;
	retryController.Start();

	Vector3 lightDirection(0.35f, -1.0f, -0.25f);
	lightDirection.Normalize();
	g_renderingEngine->SetDirectionLight(0, lightDirection, Vector3(1.5f, 1.5f, 1.5f));
	g_renderingEngine->SetAmbient(Vector3(0.60f, 0.60f, 0.62f));
	// Auto exposure otherwise offsets brighter lights; raise the target scene brightness.
	g_renderingEngine->SetSceneMiddleGray(0.38f);

	//////////////////////////////////////
	// 初期化を行うコードを書くのはここまで！！！
	//////////////////////////////////////
	// ここからゲームループ。
#if defined(K2_DEBUG) && defined(_DEBUG)
	bool fpsVisible = false;
	bool wasF1Pressed = (GetAsyncKeyState(VK_F1) & 0x8000) != 0;
#endif
	while (DispatchWindowMessage())
	{
#if defined(K2_DEBUG) && defined(_DEBUG)
		const bool f1Pressed = (GetAsyncKeyState(VK_F1) & 0x8000) != 0;
		if (f1Pressed && !wasF1Pressed && GetForegroundWindow() == g_hWnd) {
			fpsVisible = !fpsVisible;
			nsK2EngineLow::g_engine->SetFpsVisible(fpsVisible);
		}
		wasF1Pressed = f1Pressed;
#endif
		ControllerInput::Update();

		K2Engine::GetInstance()->Execute();

		// エンジンの更新・描画が終わってからリトライを処理する。
		retryController.Update();
	}

	ControllerInput::StopVibration();
	GameSettings::Save();
	K2Engine::DeleteInstance();

#ifdef _DEBUG
	ReportLiveObjects();
#endif // _DEBUG

	return 0;
}
