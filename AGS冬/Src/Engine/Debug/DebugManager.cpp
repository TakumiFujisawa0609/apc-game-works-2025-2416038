#include "Engine/Debug/DebugManager.h"

#ifdef USE_DEBUG_TOOLS

#include <string>
#include <DxLib.h>
#include <imgui/imgui.h>
#include "Engine/Core/Cursor.h"
#include "Engine/Core/Input.h"
#include "Engine/Core/Time.h"
#include "Engine/Debug/Debug.h"
#include "Engine/Debug/HierarchyWindow.h"
#include "Engine/Debug/ImGuiLayer.h"
#include "Engine/Debug/InspectorWindow.h"
#include "Engine/Debug/LogWindow.h"
#include "Engine/Debug/ShaderWindow.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Physics/CharacterController.h"
#include "Engine/Physics/Collider.h"
#include "Engine/Physics/Physics.h"
#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Rendering/Renderer.h"
#include "Engine/Rendering/RenderWorld.h"
#include "Engine/Rendering/Gizmos.h"
#include "Engine/Rendering/Graphics.h"
#include "Engine/Rendering/Shader.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Rendering/RenderPipeline.h"
#include "Engine/Scene/SceneManager.h"

bool DebugManager::isVisible_ = false;
bool DebugManager::isPaused_ = false;
bool DebugManager::isStepRequested_ = false;
GameObject* DebugManager::selected_ = nullptr;
DebugDrawSettings DebugManager::drawSettings_;

bool DebugManager::showHierarchy_ = true;
bool DebugManager::showInspector_ = true;
bool DebugManager::showStats_ = true;
bool DebugManager::showDebugDraw_ = true;
bool DebugManager::showPhysics_ = false;
bool DebugManager::showLog_ = true;
bool DebugManager::showShaders_ = false;
bool DebugManager::showDemo_ = false;

std::array<float, DebugManager::FRAME_HISTORY_COUNT> DebugManager::frameTimes_ = {};
int DebugManager::frameTimeIndex_ = 0;

namespace
{
	// コライダの色
	const Color COLLIDER_COLOR = Color(0.2f, 1.0f, 0.3f);
	const Color TRIGGER_COLOR = Color(1.0f, 0.6f, 0.1f);
	const Color CONTROLLER_COLOR = Color(0.2f, 0.9f, 1.0f);
	const Color SELECTED_COLOR = Color(1.0f, 1.0f, 0.2f);

	// レイキャストの色
	const Color CAST_MISS_COLOR = Color(0.5f, 0.9f, 0.5f, 0.6f);
	const Color CAST_HIT_COLOR = Color(1.0f, 0.3f, 0.3f);

	// 接触点の色
	const Color CONTACT_COLOR = Color(1.0f, 0.2f, 1.0f);

	// BVH・カリングの色
	const Color PHYSICS_TREE_COLOR = Color(0.3f, 0.6f, 1.0f, 0.9f);
	const Color RENDER_TREE_COLOR = Color(1.0f, 0.4f, 0.8f, 0.9f);
	const Color VISIBLE_BOUNDS_COLOR = Color(1.0f, 1.0f, 1.0f, 0.5f);
	const Color FRUSTUM_COLOR = Color(1.0f, 0.9f, 0.2f);
}

bool DebugManager::Initialize()
{
	if (!ImGuiLayer::Initialize())
	{
		Debug::LogError("ImGui の初期化に失敗しました");
		return false;
	}
	return true;
}

void DebugManager::Finalize()
{
	ImGuiLayer::Finalize();
	selected_ = nullptr;
}

void DebugManager::BeginFrame()
{
	// カーソルロック中や非表示中は、ImGui にマウスを触らせない
	if (ImGuiLayer::IsInitialized())
	{
		ImGuiIO& io = ImGui::GetIO();
		const bool isMouseDisabled = !isVisible_ || Cursor::IsLocked();
		if (isMouseDisabled)
		{
			io.ConfigFlags |= ImGuiConfigFlags_NoMouse | ImGuiConfigFlags_NoMouseCursorChange;
		}
		else
		{
			io.ConfigFlags &= ~(ImGuiConfigFlags_NoMouse | ImGuiConfigFlags_NoMouseCursorChange);
		}
	}

	ImGuiLayer::BeginFrame();

	// ビルドで書き換わった .vso / .pso を読み直す（ホットリロード）
	if (ShaderWindow::IsAutoReload())
	{
		Shader::ReloadChanged();
	}

	// デバッグキー（ImGui が入力中でも効くように、ブロックを無視して読む）
	if (Input::GetKeyDownIgnoreBlock(KEY_INPUT_F3))
	{
		SetVisible(!isVisible_);
	}
	if (Input::GetKeyDownIgnoreBlock(KEY_INPUT_F5))
	{
		SetPaused(!isPaused_);
	}
	if (Input::GetKeyDownIgnoreBlock(KEY_INPUT_F6))
	{
		if (!isPaused_)
		{
			SetPaused(true);
		}
		isStepRequested_ = true;
	}

	// ImGui を操作している間はゲームに入力を渡さない
	if (isVisible_ && ImGuiLayer::IsInitialized())
	{
		const ImGuiIO& io = ImGui::GetIO();
		Input::SetMouseBlocked(io.WantCaptureMouse && !Cursor::IsLocked());
		Input::SetKeyboardBlocked(io.WantCaptureKeyboard);
	}
	else
	{
		Input::SetMouseBlocked(false);
		Input::SetKeyboardBlocked(false);
	}

	// フレーム時間を記録（グラフ用）
	frameTimes_[frameTimeIndex_] = Time::GetUnscaledDeltaTime() * 1000.0f;
	frameTimeIndex_ = (frameTimeIndex_ + 1) % FRAME_HISTORY_COUNT;
}

bool DebugManager::ShouldUpdateGame(bool& outIsStep)
{
	outIsStep = false;
	if (!isPaused_)
	{
		return true;
	}
	if (isStepRequested_)
	{
		isStepRequested_ = false;
		outIsStep = true;
		return true;
	}
	return false;
}

void DebugManager::DrawWorld(Scene* scene)
{
	// 選択中の GameObject が消えていたら選択を外す
	if (selected_ != nullptr && (scene == nullptr || !scene->Contains(selected_)))
	{
		selected_ = nullptr;
	}

	// 線はデバッグ画面を開いている間だけ描く（Unity のゲームビューで Gizmos を切っている状態が既定）
	if (!isVisible_)
	{
		return;
	}

	// 線は Z バッファに書き込まない。手前に描く設定なら Z テストもしない
	SetUseZBuffer3D(drawSettings_.drawOnTop ? FALSE : TRUE);
	SetWriteZBuffer3D(FALSE);

	if (drawSettings_.showGrid)
	{
		Gizmos::SetColor(Color(0.6f, 0.6f, 0.6f, 0.35f));
		Gizmos::DrawGrid(Vector3::ZERO, 30.0f, 1.0f);
	}
	if (drawSettings_.showAxes)
	{
		Gizmos::DrawAxes(Vector3(0.0f, 0.01f, 0.0f), 1.5f);
	}
	if (drawSettings_.showColliders)
	{
		DrawColliders();
	}
	if (drawSettings_.showContacts)
	{
		DrawContacts();
	}
	if (drawSettings_.showCasts)
	{
		DrawCasts();
	}
	if (drawSettings_.showPhysicsTree && scene != nullptr)
	{
		DrawTree(scene->GetPhysicsWorld().GetTree(), PHYSICS_TREE_COLOR);
	}
	if (scene != nullptr)
	{
		DrawRenderWorld(scene);
	}
	if (drawSettings_.showGizmos && scene != nullptr)
	{
		scene->DrawGizmos();
	}
	Debug::RenderLines();

	// 元に戻す
	Gizmos::SetColor(Color::WHITE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetUseZBuffer3D(TRUE);
	SetWriteZBuffer3D(TRUE);
}

void DebugManager::DrawGUI(Scene* scene)
{
	if (!isVisible_)
	{
		DrawPauseText();
		ImGuiLayer::EndFrame();
		return;
	}

	DrawMenuBar(scene);
	DrawOverlay();

	if (showHierarchy_)
	{
		HierarchyWindow::Draw(scene, selected_, &showHierarchy_);
	}
	if (showInspector_)
	{
		InspectorWindow::Draw(selected_, &showInspector_);
	}
	if (showStats_)
	{
		DrawStatsWindow(scene);
	}
	if (showDebugDraw_)
	{
		DrawDebugDrawWindow();
	}
	if (showPhysics_)
	{
		DrawPhysicsWindow();
	}
	if (showLog_)
	{
		LogWindow::Draw(&showLog_);
	}
	if (showShaders_)
	{
		ShaderWindow::Draw(&showShaders_);
	}
	if (showDemo_)
	{
		ImGui::ShowDemoWindow(&showDemo_);
	}

	ImGuiLayer::EndFrame();
}

bool DebugManager::IsVisible()
{
	return isVisible_;
}

void DebugManager::SetVisible(bool isVisible)
{
	isVisible_ = isVisible;
	if (isVisible_)
	{
		// デバッグ画面を操作できるようにカーソルを出す
		Cursor::SetLockState(CURSOR_LOCK_MODE::NONE);
	}
}

bool DebugManager::IsPaused()
{
	return isPaused_;
}

void DebugManager::SetPaused(bool isPaused)
{
	isPaused_ = isPaused;
	isStepRequested_ = false;
}

GameObject* DebugManager::GetSelected()
{
	return selected_;
}

void DebugManager::Select(GameObject* gameObject)
{
	selected_ = gameObject;
}

DebugDrawSettings& DebugManager::GetDrawSettings()
{
	return drawSettings_;
}

void DebugManager::DrawMenuBar(Scene* scene)
{
	if (!ImGui::BeginMainMenuBar())
	{
		return;
	}

	if (ImGui::BeginMenu("ウィンドウ"))
	{
		ImGui::MenuItem("ヒエラルキー", nullptr, &showHierarchy_);
		ImGui::MenuItem("インスペクタ", nullptr, &showInspector_);
		ImGui::MenuItem("統計", nullptr, &showStats_);
		ImGui::MenuItem("デバッグ表示", nullptr, &showDebugDraw_);
		ImGui::MenuItem("物理設定", nullptr, &showPhysics_);
		ImGui::MenuItem("ログ", nullptr, &showLog_);
		ImGui::MenuItem("シェーダー", nullptr, &showShaders_);
		ImGui::Separator();
		ImGui::MenuItem("ImGui デモ", nullptr, &showDemo_);
		ImGui::EndMenu();
	}

	if (ImGui::BeginMenu("表示"))
	{
		ImGui::MenuItem("コライダ", nullptr, &drawSettings_.showColliders);
		ImGui::MenuItem("接触点", nullptr, &drawSettings_.showContacts);
		ImGui::MenuItem("レイキャスト", nullptr, &drawSettings_.showCasts);
		ImGui::MenuItem("Gizmos", nullptr, &drawSettings_.showGizmos);
		ImGui::MenuItem("グリッド", nullptr, &drawSettings_.showGrid);
		ImGui::MenuItem("手前に描く", nullptr, &drawSettings_.drawOnTop);
		ImGui::EndMenu();
	}

	if (ImGui::BeginMenu("シーン"))
	{
		if (ImGui::MenuItem("読み直す"))
		{
			SceneManager::ReloadActiveScene();
		}
		ImGui::Separator();
		for (const std::string& name : SceneManager::GetSceneNames())
		{
			const bool isActive = scene != nullptr && scene->GetName() == name;
			if (ImGui::MenuItem(name.c_str(), nullptr, isActive))
			{
				SceneManager::LoadScene(name);
			}
		}
		ImGui::EndMenu();
	}

	ImGui::Separator();
	if (ImGui::MenuItem(isPaused_ ? "再開 (F5)" : "一時停止 (F5)"))
	{
		SetPaused(!isPaused_);
	}
	if (ImGui::MenuItem("コマ送り (F6)"))
	{
		if (!isPaused_)
		{
			SetPaused(true);
		}
		isStepRequested_ = true;
	}

	ImGui::Separator();
	ImGui::TextDisabled("F3: 閉じる　右ドラッグ: カメラ回転");

	ImGui::EndMainMenuBar();
}

void DebugManager::DrawStatsWindow(Scene* scene)
{
	ImGui::SetNextWindowPos(ImVec2(10.0f, 400.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(300.0f, 270.0f), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("統計", &showStats_))
	{
		ImGui::End();
		return;
	}

	ImGui::Text("FPS: %.1f", GetFPS());
	ImGui::Text("フレーム時間: %.2f ms", Time::GetUnscaledDeltaTime() * 1000.0f);
	ImGui::PlotLines("##FrameTime", frameTimes_.data(), FRAME_HISTORY_COUNT, frameTimeIndex_,
		"フレーム時間 (ms)", 0.0f, 40.0f, ImVec2(-1.0f, 50.0f));

	ImGui::Separator();
	ImGui::Text("フレーム数: %d", Time::GetFrameCount());
	ImGui::Text("ゲーム時間: %.2f 秒", Time::GetTime());
	float timeScale = Time::GetTimeScale();
	if (ImGui::SliderFloat("timeScale", &timeScale, 0.0f, 2.0f))
	{
		Time::SetTimeScale(timeScale);
	}
	ImGui::SameLine();
	if (ImGui::SmallButton("1x"))
	{
		Time::SetTimeScale(1.0f);
	}

	ImGui::Separator();
	ImGui::Text("描画回数: %d", GetDrawCallCount());
	ImGui::Text("シェーダー描画: %d 回", Graphics::GetDrawCallCount());
	ImGui::Text("ポストエフェクト: %d 個", RenderPipeline::GetActiveEffectCount());
	ImGui::Text("GameObject: %d", scene != nullptr ? static_cast<int>(scene->GetGameObjects().size()) : 0);
	ImGui::Text("レイキャスト（このフレーム）: %d", static_cast<int>(Physics::GetCastRecords().size()));

	if (scene != nullptr)
	{
		// カリング：BVH で視錐台の外の物を描画命令を作る前に捨てる
		RenderWorld& renderWorld = scene->GetRenderWorld();
		const RenderStats& renderStats = renderWorld.GetStats();
		ImGui::SeparatorText("カリング");
		ImGui::Text("Renderer: %d 個中 %d 個が映る", renderStats.rendererCount, renderStats.visibleCount);
		ImGui::Text("描画命令: %d（うち半透明 %d）", renderStats.commandCount, renderStats.transparentCount);
		ImGui::Text("BVH の高さ: %d", renderWorld.GetTree().GetHeight());
		bool isCullingEnabled = renderWorld.IsCullingEnabled();
		if (ImGui::Checkbox("カリングする", &isCullingEnabled))
		{
			renderWorld.SetCullingEnabled(isCullingEnabled);
		}
		ImGui::SameLine();
		bool isCullingFrozen = renderWorld.IsCullingFrozen();
		if (ImGui::Checkbox("視錐台を止める", &isCullingFrozen))
		{
			renderWorld.SetCullingFrozen(isCullingFrozen);
		}

		// 当たり判定：BVH で候補を絞ってから詳細判定する。総当たりならいくつ調べたかと比べる
		const PhysicsWorld& physicsWorld = scene->GetPhysicsWorld();
		const PhysicsStats& physicsStats = physicsWorld.GetStats();
		ImGui::SeparatorText("当たり判定");
		ImGui::Text("コライダ: %d（BVH の高さ %d）", static_cast<int>(physicsWorld.GetColliders().size()), physicsWorld.GetTree().GetHeight());
		ImGui::Text("問い合わせ: %d 回", physicsStats.queryCount);
		ImGui::Text("詳細判定: %d 回（総当たりなら %d 回）", physicsStats.candidateCount, physicsStats.bruteForceCount);
		ImGui::Text("トリガーの重なり: %d 組", physicsStats.triggerPairCount);
	}

	ImGui::Separator();
	if (ImGui::Button(isPaused_ ? "再開" : "一時停止"))
	{
		SetPaused(!isPaused_);
	}
	ImGui::SameLine();
	if (ImGui::Button("コマ送り"))
	{
		if (!isPaused_)
		{
			SetPaused(true);
		}
		isStepRequested_ = true;
	}
	if (isPaused_)
	{
		ImGui::SameLine();
		ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "一時停止中");
	}

	ImGui::End();
}

void DebugManager::DrawDebugDrawWindow()
{
	ImGui::SetNextWindowPos(ImVec2(10.0f, 680.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(300.0f, 300.0f), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("デバッグ表示", &showDebugDraw_))
	{
		ImGui::End();
		return;
	}

	ImGui::Checkbox("コライダ", &drawSettings_.showColliders);
	ImGui::SameLine();
	ImGui::Checkbox("トリガー", &drawSettings_.showTriggers);
	ImGui::Checkbox("接触点と法線", &drawSettings_.showContacts);
	ImGui::Checkbox("レイキャスト", &drawSettings_.showCasts);
	ImGui::Checkbox("Gizmos", &drawSettings_.showGizmos);
	ImGui::Checkbox("グリッド", &drawSettings_.showGrid);
	bool isPostEffectsEnabled = RenderPipeline::IsPostEffectsEnabled();
	if (ImGui::Checkbox("ポストエフェクト", &isPostEffectsEnabled))
	{
		RenderPipeline::SetPostEffectsEnabled(isPostEffectsEnabled);
	}
	ImGui::SameLine();
	ImGui::Checkbox("原点の軸", &drawSettings_.showAxes);
	ImGui::Checkbox("手前に描く（物の裏も見える）", &drawSettings_.drawOnTop);
	ImGui::Checkbox("当たり判定の BVH", &drawSettings_.showPhysicsTree);
	ImGui::SameLine();
	ImGui::Checkbox("描画の BVH", &drawSettings_.showRenderTree);
	ImGui::Checkbox("映っている物の箱", &drawSettings_.showRenderBounds);
	ImGui::SameLine();
	ImGui::Checkbox("止めた視錐台", &drawSettings_.showCullingFrustum);

	if (ImGui::TreeNode("表示するレイヤー"))
	{
		for (int layer = 0; layer < CollisionLayer::LAYER_COUNT; ++layer)
		{
			const std::string& name = CollisionLayer::GetName(layer);
			if (name.empty())
			{
				continue;
			}
			bool isShown = (drawSettings_.layerMask & CollisionLayer::ToMask(layer)) != 0;
			const std::string label = std::to_string(layer) + ": " + name;
			if (ImGui::Checkbox(label.c_str(), &isShown))
			{
				if (isShown)
				{
					drawSettings_.layerMask |= CollisionLayer::ToMask(layer);
				}
				else
				{
					drawSettings_.layerMask &= ~CollisionLayer::ToMask(layer);
				}
			}
		}
		ImGui::TreePop();
	}

	ImGui::Separator();
	ImGui::TextColored(ImVec4(COLLIDER_COLOR.r, COLLIDER_COLOR.g, COLLIDER_COLOR.b, 1.0f), "■ コライダ");
	ImGui::SameLine();
	ImGui::TextColored(ImVec4(TRIGGER_COLOR.r, TRIGGER_COLOR.g, TRIGGER_COLOR.b, 1.0f), "■ トリガー");
	ImGui::TextColored(ImVec4(CONTROLLER_COLOR.r, CONTROLLER_COLOR.g, CONTROLLER_COLOR.b, 1.0f), "■ CharacterController");
	ImGui::TextColored(ImVec4(SELECTED_COLOR.r, SELECTED_COLOR.g, SELECTED_COLOR.b, 1.0f), "■ 選択中");
	ImGui::TextColored(ImVec4(CAST_HIT_COLOR.r, CAST_HIT_COLOR.g, CAST_HIT_COLOR.b, 1.0f), "■ レイ（当たり）");
	ImGui::SameLine();
	ImGui::TextColored(ImVec4(CONTACT_COLOR.r, CONTACT_COLOR.g, CONTACT_COLOR.b, 1.0f), "■ 接触点");

	ImGui::End();
}

void DebugManager::DrawPhysicsWindow()
{
	ImGui::SetNextWindowSize(ImVec2(420.0f, 300.0f), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("物理設定", &showPhysics_))
	{
		ImGui::End();
		return;
	}

	Vector3 gravity = Physics::GetGravity();
	if (ImGui::DragFloat3("重力", &gravity.x, 0.1f))
	{
		Physics::SetGravity(gravity);
	}
	ImGui::SameLine();
	if (ImGui::SmallButton("初期値"))
	{
		Physics::SetGravity(Vector3(0.0f, -9.81f, 0.0f));
	}

	// 名前の付いたレイヤーだけで衝突表を作る
	int namedLayers[CollisionLayer::LAYER_COUNT] = {};
	int namedCount = 0;
	for (int layer = 0; layer < CollisionLayer::LAYER_COUNT; ++layer)
	{
		if (!CollisionLayer::GetName(layer).empty())
		{
			namedLayers[namedCount++] = layer;
		}
	}

	ImGui::SeparatorText("レイヤー衝突表");
	if (namedCount > 0 && ImGui::BeginTable("LayerMatrix", namedCount + 1, ImGuiTableFlags_Borders | ImGuiTableFlags_SizingFixedFit))
	{
		ImGui::TableSetupColumn("");
		for (int i = 0; i < namedCount; ++i)
		{
			ImGui::TableSetupColumn(CollisionLayer::GetName(namedLayers[i]).c_str());
		}
		ImGui::TableHeadersRow();

		for (int row = 0; row < namedCount; ++row)
		{
			ImGui::TableNextRow();
			ImGui::TableSetColumnIndex(0);
			ImGui::TextUnformatted(CollisionLayer::GetName(namedLayers[row]).c_str());
			for (int column = 0; column < namedCount; ++column)
			{
				ImGui::TableSetColumnIndex(column + 1);
				// 対称なので下半分だけ出す
				if (column > row)
				{
					continue;
				}
				ImGui::PushID(row * CollisionLayer::LAYER_COUNT + column);
				bool canCollide = CollisionLayer::CanCollide(namedLayers[row], namedLayers[column]);
				if (ImGui::Checkbox("##collide", &canCollide))
				{
					CollisionLayer::SetCollision(namedLayers[row], namedLayers[column], canCollide);
				}
				ImGui::PopID();
			}
		}
		ImGui::EndTable();
	}

	ImGui::End();
}

void DebugManager::DrawOverlay()
{
	const ImGuiViewport* viewport = ImGui::GetMainViewport();
	ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + viewport->WorkSize.x - 10.0f, viewport->WorkPos.y + 10.0f), ImGuiCond_Always, ImVec2(1.0f, 0.0f));
	ImGui::SetNextWindowBgAlpha(0.4f);
	const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings
		| ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoInputs;
	if (ImGui::Begin("##Overlay", nullptr, flags))
	{
		ImGui::Text("FPS %.0f", GetFPS());
		if (isPaused_)
		{
			ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "一時停止中（F5 再開 / F6 コマ送り）");
		}
	}
	ImGui::End();
}

void DebugManager::DrawPauseText()
{
	if (isPaused_)
	{
		DrawString(10, 10, L"一時停止中（F5 で再開 / F6 でコマ送り / F3 でデバッグ画面）", GetColor(255, 220, 60));
	}
}

void DebugManager::DrawColliders()
{
	for (Collider* collider : Physics::GetColliders())
	{
		if ((drawSettings_.layerMask & CollisionLayer::ToMask(collider->GetLayer())) == 0)
		{
			continue;
		}
		if (collider->IsTrigger() && !drawSettings_.showTriggers)
		{
			continue;
		}

		Color color = COLLIDER_COLOR;
		if (collider->IsTrigger())
		{
			color = TRIGGER_COLOR;
		}
		else if (dynamic_cast<CharacterController*>(collider) != nullptr)
		{
			color = CONTROLLER_COLOR;
		}
		if (collider->GetGameObject() == selected_)
		{
			color = SELECTED_COLOR;
		}
		collider->DrawGizmo(color);
	}
}

void DebugManager::DrawContacts()
{
	for (Collider* collider : Physics::GetColliders())
	{
		const CharacterController* controller = dynamic_cast<const CharacterController*>(collider);
		if (controller == nullptr)
		{
			continue;
		}
		Gizmos::SetColor(CONTACT_COLOR);
		for (const CharacterController::Contact& contact : controller->GetContacts())
		{
			Gizmos::DrawCross(contact.point, 0.15f);
			Gizmos::DrawArrow(contact.point, contact.normal * 0.5f);
		}
	}
}

void DebugManager::DrawCasts()
{
	for (const PhysicsCastRecord& record : Physics::GetCastRecords())
	{
		Gizmos::SetColor(record.isHit ? CAST_HIT_COLOR : CAST_MISS_COLOR);
		Gizmos::DrawLine(record.origin, record.end);
		if (record.radius > 0.0f)
		{
			Gizmos::DrawWireSphere(record.end, record.radius);
		}
		if (record.isHit)
		{
			Gizmos::DrawCross(record.end, 0.1f);
			Gizmos::DrawArrow(record.end, record.hitNormal * 0.3f);
		}
	}
}

void DebugManager::DrawTree(const DynamicAabbTree& tree, const Color& color)
{
	tree.VisitNodes([&color](const Bounds& bounds, int depth, bool isLeaf)
	{
		// 根に近い大きな箱ほど薄くして、葉（物 1 つ）の箱を目立たせる
		const float alpha = isLeaf ? color.a : color.a * Mathf::Max(0.15f, 1.0f - depth * 0.12f) * 0.5f;
		Gizmos::SetColor(Color(color.r, color.g, color.b, alpha));
		Gizmos::DrawWireCube(bounds.GetCenter(), bounds.GetSize());
	});
}

void DebugManager::DrawRenderWorld(Scene* scene)
{
	const RenderWorld& renderWorld = scene->GetRenderWorld();
	if (drawSettings_.showRenderTree)
	{
		DrawTree(renderWorld.GetTree(), RENDER_TREE_COLOR);
	}
	if (drawSettings_.showRenderBounds)
	{
		Gizmos::SetColor(VISIBLE_BOUNDS_COLOR);
		for (const Renderer* renderer : renderWorld.GetVisibleRenderers())
		{
			const Bounds bounds = renderer->GetBounds();
			if (bounds.IsValid())
			{
				Gizmos::DrawWireCube(bounds.GetCenter(), bounds.GetSize());
			}
		}
	}
	// 止めた視錐台は、カメラを動かして外から見たときにだけ意味がある
	if (drawSettings_.showCullingFrustum && renderWorld.IsCullingFrozen())
	{
		const auto& corners = renderWorld.GetCullingFrustum().GetCorners();
		Gizmos::SetColor(FRUSTUM_COLOR);
		for (int i = 0; i < 4; ++i)
		{
			const int next = (i + 1) % 4;
			Gizmos::DrawLine(corners[i], corners[next]);			// 手前の四角
			Gizmos::DrawLine(corners[i + 4], corners[next + 4]);	// 奥の四角
			Gizmos::DrawLine(corners[i], corners[i + 4]);			// 手前と奥をつなぐ辺
		}
	}
}

#endif
