#include "Application.h"
#include "Audio.h"
#include "Device.h"
#include "Window.h"
#include "Input.h"
#include "Renderer.h"
#include "SceneManager.h"
#include "ImGuiManager.h"
#include "CPUTimer.h"
#include "GPUTimer.h"
#include "Logger.h"
#include <cassert>

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "dxcompiler.lib")
#pragma comment(lib, "Dbghelp.lib")

Application::Application() {
	// デルタタイマーの初期化
	deltaTimer_ = std::make_unique<CPUTimer>();

	// CPUタイマーの初期化
	cpuTimer_ = std::make_unique<CPUTimer>();
	cpuTimer_->Begin();	// CPUタイマーの開始

	// COMライブラリの初期化
	HRESULT hr = CoInitializeEx(0, COINIT_MULTITHREADED);
	assert(SUCCEEDED(hr));

	// ログファイルを開く
	logStream_ = Logger::OpenLogFile();

	// ウィンドウの初期化
	CPUTimer logTimer;
	logTimer.Begin();
	window_ = std::make_unique<Window>();
	window_->Initialize();
	logTimer.End();
	Logger::Log(logStream_, "Create Window " + std::to_string(logTimer.GetMs()) + " ms\n");

	// デバイスの初期化
	logTimer.Begin();
	device_ = std::make_unique<Device>();
	device_->Initialize(logStream_, *window_);
	logTimer.End();
	Logger::Log(logStream_, "Create Device " + std::to_string(logTimer.GetMs()) + " ms\n");

	// オーディオの初期化
	logTimer.Begin();
	audio_ = std::make_unique<Audio>(&logStream_);
	audio_->Initialize();
	logTimer.End();
	Logger::Log(logStream_, "Create Audio " + std::to_string(logTimer.GetMs()) + " ms\n");

	// インプットの初期化
	logTimer.Begin();
	input_ = std::make_unique<Input>();
	input_->Initialize(*window_);
	logTimer.End();
	Logger::Log(logStream_, "Create Input " + std::to_string(logTimer.GetMs()) + " ms\n");

	// レンダラーの初期化
	logTimer.Begin();
	renderer_ = std::make_unique<Renderer>(device_.get());
	renderer_->Initialize(logStream_);
	logTimer.End();
	Logger::Log(logStream_, "Create Renderer " + std::to_string(logTimer.GetMs()) + " ms\n");

	// シーンマネージャーの初期化
	logTimer.Begin();
	sceneManager_ = std::make_unique<SceneManager>();
	sceneManager_->Initialize(device_.get(), input_.get(), audio_.get(), renderer_.get(), &logStream_);
	logTimer.End();
	Logger::Log(logStream_, "Create SceneManager " + std::to_string(logTimer.GetMs()) + " ms\n");

	// GPUタイマーの初期化
	gpuTimer_ = std::make_unique<GPUTimer>(device_.get());
}

Application::~Application() {
	device_->Finalize();	// デバイスの終了処理
	window_->Finalize();	// ウィンドウの終了処理

	// ログファイルを閉じる
	if (logStream_.is_open()) {
		logStream_.close();
	}

	CoUninitialize();	// COMライブラリの終了
}

void Application::Run() {
	float elapsedTime = 0.0f;	// 経過時間
	uint32_t frameCount = 0;	// フレームカウント
	bool isInitialized = false;	// 初期化フラグ
	// ウィンドウの×ボタンが押されるまでループ
	while (true) {
		float deltaTime = static_cast<float>(deltaTimer_->GetMs() / 1000.0);	// デルタタイムの取得
		deltaTimer_->Begin();		// デルタタイマーの開始
		elapsedTime += deltaTime;	// 経過時間の更新
		frameCount++;				// フレームカウントの更新
		if (elapsedTime >= 1.0f) {
			std::string message = "FPS: " + std::to_string(frameCount / elapsedTime) + "\n";
			OutputDebugStringA(message.c_str());
			elapsedTime = 0.0f;
			frameCount = 0;
		}

		// Windowsのメッセージ処理
		if (window_->ProcessMessage()) {
			break;
		}
		
		device_->NewFrame();	// フレームの開始処理

		input_->Update();	// インプットの開始処理

		ImGuiManager::Begin();	// ImGuiの開始処理

#ifdef USE_IMGUI
		ImGui::Text("Framerate: %.2f fps", ImGui::GetIO().Framerate);	// フレームレートをImGuiに表示
		ImGui::Text("CPU Time: %.2f ms", cpuTimer_->GetMs());	// CPUタイムをImGuiに表示
		ImGui::Text("GPU Time: %.2f ms", gpuTimer_->GetMs());	// GPUタイムをImGuiに表示
#endif // USE_IMGUI

		std::string message = "CPU Time: " + std::to_string(cpuTimer_->GetMs()) + " ms, GPU Time: " + std::to_string(gpuTimer_->GetMs()) + " ms\n";
		OutputDebugStringA(message.c_str());

		if (isInitialized) {
			cpuTimer_->Begin();	// CPUタイマーの開始
		}

		sceneManager_->Update(deltaTime);	// 更新処理

		ImGuiManager::End();	// ImGuiの終了処理

		gpuTimer_->Begin();	// GPUタイマーの開始

		renderer_->Render();	// 描画処理

		gpuTimer_->End();	// GPUタイマーの終了
		gpuTimer_->Resolve();	// GPUタイマーの結果をReadbackBufferにコピー

		sceneManager_->EndFrame();	// フレームの終了処理

		cpuTimer_->End();	// CPUタイマーの終了

		if (!isInitialized) {
			Logger::Log(logStream_, "Application Initialization Time: " + std::to_string(cpuTimer_->GetMs()) + " ms\n");
			isInitialized = true;	// 初期化フラグを立てる
		}

		ImGuiManager::Draw(device_->GetCommandList());	// ImGuiの描画

		device_->EndFrame();	// 描画終了処理

		deltaTimer_->End();	// デルタタイマーの終了
	}
}