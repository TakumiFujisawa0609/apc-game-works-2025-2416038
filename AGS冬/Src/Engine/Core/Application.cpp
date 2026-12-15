#include "Engine/Core/Application.h"

#include <DxLib.h>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Core/Input.h"
#include "Engine/Core/Resources.h"
#include "Engine/Core/Screen.h"
#include "Engine/Core/Time.h"
#include "Engine/Debug/Debug.h"
#include "Engine/Debug/DebugManager.h"
#include "Engine/Debug/ImGuiLayer.h"
#include "Engine/Physics/Physics.h"
#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Rendering/Graphics.h"
#include "Engine/Rendering/PrimitiveMesh.h"
#include "Engine/Rendering/RenderPipeline.h"
#include "Engine/Rendering/Shader.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/SceneManager.h"
#include "Engine/UI/UINavigation.h"

namespace
{
	// 背景（空）の色
	constexpr int SKY_COLOR_RED = 150;
	constexpr int SKY_COLOR_GREEN = 195;
	constexpr int SKY_COLOR_BLUE = 235;

	// コマ送り 1 回で進める時間（秒）
	constexpr float STEP_DELTA_TIME = 1.0f / 60.0f;
}

bool Application::isQuitRequested_ = false;

Application::Application()
{
}

Application::~Application()
{
	Finalize();
}

bool Application::Initialize(const ApplicationSettings& settings)
{
	SetOutApplicationLogValidFlag(FALSE);
	Screen::Setup(settings.resolution, settings.isFullScreen, settings.isVSync);
	Time::SetTargetFrameRate(settings.targetFrameRate);
	ChangeWindowMode(settings.isFullScreen ? FALSE : TRUE);
	SetGraphMode(settings.resolution.width, settings.resolution.height, 32);
	SetMainWindowText(settings.title.c_str());
	SetWaitVSyncFlag(settings.isVSync ? TRUE : FALSE);
	SetAlwaysRunFlag(TRUE);

	// 実行中に解像度やフルスクリーンを変えても、読み込んだ画像・モデル・シェーダーを消さない
	SetChangeScreenModeGraphicsSystemResetFlag(FALSE);

	// フルスクリーンは「デスクトップの解像度のまま、ゲームの画面を拡大して映す」方式にする
	// （モニターの表示モードを切り替えないので、切り替えが速く、ほかのウィンドウも乱れない）
	SetFullScreenResolutionMode(DX_FSRESOLUTIONMODE_DESKTOP);
	SetFullScreenScalingMode(DX_FSSCALINGMODE_BILINEAR);

	// ImGui の DX11 バックエンドを使うため Direct3D 11 にする
	SetUseDirect3DVersion(DX_DIRECT3D_11);

	if (DxLib_Init() == -1)
	{
		return false;
	}

	SetupDrawState();

	// 自作シェーダーで描く準備（定数バッファ・白い画像・コピー用シェーダー）
	if (!Graphics::Initialize())
	{
		Debug::LogError("シェーダー描画の準備に失敗しました（3D が描かれない可能性があります）");
	}
	if (!RenderPipeline::Initialize(settings.resolution.width, settings.resolution.height))
	{
		Debug::LogWarning("ポストエフェクト用の画像を作れませんでした（ポストエフェクトは無効になります）");
	}

#ifdef USE_DEBUG_TOOLS
	DebugManager::Initialize();
#endif

	isInitialized_ = true;
	Debug::Log("アプリケーションを初期化しました");
	return true;
}

void Application::Run()
{
	if (!isInitialized_)
	{
		return;
	}

	// 最初のシーンの読み込み（Main.cpp で LoadScene 済みのもの）
	SceneManager::ProcessPendingLoad();

	while (!isQuitRequested_ && ProcessMessage() == 0)
	{
		Tick();
	}
}

void Application::Finalize()
{
	if (!isInitialized_)
	{
		return;
	}
	// コンポーネントが持っているハンドルを消してから、共有の画像・モデル・フォントを消す
	SceneManager::UnloadActiveScene();
	RenderPipeline::Finalize();
	Graphics::Finalize();
	PrimitiveMesh::ReleaseAll();
	Resources::UnloadAll();
	Shader::UnloadAll();

#ifdef USE_DEBUG_TOOLS
	DebugManager::Finalize();
#endif

	DxLib_End();
	isInitialized_ = false;
}

void Application::Tick()
{
	Time::Update();
	Input::Update();
	UINavigation::Update(Time::GetUnscaledDeltaTime());

	bool isUpdate = true;
#ifdef USE_DEBUG_TOOLS
	DebugManager::BeginFrame();
	bool isStep = false;
	isUpdate = DebugManager::ShouldUpdateGame(isStep);
	if (isStep)
	{
		Time::OverrideDeltaTime(STEP_DELTA_TIME);
	}
#endif

	if (isUpdate)
	{
		UpdateGame();
	}
	else
	{
		// 一時停止中はゲーム内の時間を進めない
		Time::OverrideDeltaTime(0.0f);
	}

	if (Scene* scene = SceneManager::GetActiveScene())
	{
		scene->ProcessDestroy();
	}

	// フェードは一時停止中も進める
	SceneManager::UpdateTransition(Time::GetUnscaledDeltaTime());

	Render();

	// 上限のフレームレートを超えないよう待ってから画面を切り替える
	Time::WaitForTargetFrameRate();
	ScreenFlip();

	// 画面の作り直しとシーンの切り替えは、フレームの切れ目でまとめて行う
	ApplyScreenChange();
	SceneManager::ProcessPendingLoad();
}

void Application::UpdateGame()
{
	Scene* scene = SceneManager::GetActiveScene();
	if (scene == nullptr)
	{
		return;
	}

	// 前のフレームのデバッグ表示を片付ける
	Debug::UpdateLines(Time::GetDeltaTime());
	Physics::ClearCastRecords();

	// 物理の世界に、Update などで動いた Transform を反映しておく（Unity の Physics.SyncTransforms 相当）
	PhysicsWorld& physicsWorld = scene->GetPhysicsWorld();
	physicsWorld.ResetStats();
	physicsWorld.SyncTransforms();

	// 固定間隔の更新（たまった時間の分だけ呼ぶ）
	fixedTimeAccumulator_ += Time::GetDeltaTime();
	const float fixedDeltaTime = Time::GetFixedDeltaTime();
	int fixedSteps = 0;
	while (fixedTimeAccumulator_ >= fixedDeltaTime && fixedSteps < MAX_FIXED_STEPS_PER_FRAME)
	{
		scene->FixedUpdate();
		fixedTimeAccumulator_ -= fixedDeltaTime;
		++fixedSteps;
	}
	if (fixedSteps >= MAX_FIXED_STEPS_PER_FRAME)
	{
		// 追いつけないときは捨てる
		fixedTimeAccumulator_ = 0.0f;
	}

	scene->Update();

	// Update で動いた物を反映してから、トリガーの出入りを調べて OnTriggerEnter / Exit を呼ぶ
	physicsWorld.SyncTransforms();
	physicsWorld.UpdateTriggers();

	scene->LateUpdate();
}

void Application::Render()
{
	Scene* scene = SceneManager::GetActiveScene();

	// 3D（ポストエフェクトがあれば別の画像に描いてから、エフェクトをかけて裏画面へ）
	RenderPipeline::BeginScene();
	if (scene != nullptr)
	{
		scene->Render();
	}
	RenderPipeline::EndScene();

#ifdef USE_DEBUG_TOOLS
	// コライダなどの線（ポストエフェクトの影響を受けないよう後から描く）
	DebugManager::DrawWorld(scene);
#endif
	RenderPipeline::RestoreDepthBuffer();

	// UI → シーン切り替えのフェード → ImGui の順に重ねる
	if (scene != nullptr)
	{
		scene->RenderUI();
	}
	SceneManager::RenderTransition();

#ifdef USE_DEBUG_TOOLS
	DebugManager::DrawGUI(scene);
#endif
}

void Application::Quit()
{
	isQuitRequested_ = true;
}

void Application::SetupDrawState()
{
	SetDrawScreen(DX_SCREEN_BACK);
	SetBackgroundColor(SKY_COLOR_RED, SKY_COLOR_GREEN, SKY_COLOR_BLUE);
	SetUseZBuffer3D(TRUE);
	SetWriteZBuffer3D(TRUE);
	SetUseBackCulling(FALSE);
}

void Application::ApplyScreenChange()
{
	if (!Screen::HasPendingChange())
	{
		return;
	}
	Screen::State previous;
	const Screen::State next = Screen::TakePendingChange(previous);
	const bool isModeChanged = previous.isFullScreen != next.isFullScreen || !(previous.resolution == next.resolution);

	if (previous.isVSync != next.isVSync)
	{
		SetWaitVSyncFlag(next.isVSync ? TRUE : FALSE);
	}
	if (!isModeChanged)
	{
		return;
	}

#ifdef USE_DEBUG_TOOLS
	ImGuiLayer::OnBeforeScreenChange();
#endif
	if (previous.isFullScreen != next.isFullScreen)
	{
		ChangeWindowMode(next.isFullScreen ? FALSE : TRUE);
	}
	if (SetGraphMode(next.resolution.width, next.resolution.height, 32) != DX_CHANGESCREEN_OK)
	{
		Debug::LogWarning("解像度を変えられませんでした: " + std::to_string(next.resolution.width) + "x" + std::to_string(next.resolution.height));
	}

	// 画面を作り直すと描画の設定は初期値に戻るので、設定し直す。画面と同じ大きさの画像も作り直す
	SetupDrawState();
	RenderPipeline::Resize(next.resolution.width, next.resolution.height);
#ifdef USE_DEBUG_TOOLS
	ImGuiLayer::OnAfterScreenChange();
#endif
	Input::ResetMouseDelta();
	Debug::Log("画面を変更しました: " + std::to_string(next.resolution.width) + "x" + std::to_string(next.resolution.height)
		+ (next.isFullScreen ? "（フルスクリーン）" : "（ウィンドウ）"));
}
