#pragma once

#include "Engine/Core/EngineConfig.h"

#ifdef USE_DEBUG_TOOLS

#include <array>
#include "Engine/Math/Color.h"
#include "Engine/Physics/CollisionLayer.h"

class Scene;
class DynamicAabbTree;
class GameObject;

// デバッグ表示（3D の線）の設定
struct DebugDrawSettings
{
	bool showColliders = true;							// コライダ
	bool showTriggers = true;							// トリガーのコライダ
	bool showContacts = true;							// CharacterController の接触点と法線
	bool showCasts = true;								// レイキャスト・SphereCast
	bool showGizmos = true;								// 各コンポーネントの OnDrawGizmos
	bool showGrid = false;								// 地面のグリッド
	bool showAxes = true;								// 原点の XYZ 軸
	bool drawOnTop = false;								// 物の後ろでも見えるように手前に描く
	bool showPhysicsTree = false;						// 当たり判定の BVH（広域判定の箱の木）
	bool showRenderTree = false;						// 描画の BVH（カリングの箱の木）
	bool showRenderBounds = false;						// 映っている Renderer の箱
	bool showCullingFrustum = true;						// カリングを止めたときの視錐台
	unsigned int layerMask = CollisionLayer::ALL;		// 表示するコライダのレイヤー
};

// デバッグ機能のまとめ役
// F3：デバッグ画面の表示切替　F5：一時停止 / 再開　F6：一時停止中のコマ送り
class DebugManager
{
public:
	/// <summary>
	/// 初期化する（ImGui を使えるようにする）
	/// </summary>
	/// <returns>成功したか</returns>
	static bool Initialize();

	/// <summary>
	/// 後片付け
	/// </summary>
	static void Finalize();

	/// <summary>
	/// フレームの始まり（ImGui のフレーム開始、デバッグキー、入力のブロック）。Input::Update の後に呼ぶ
	/// </summary>
	static void BeginFrame();

	/// <summary>
	/// このフレームでゲームを進めるか（一時停止とコマ送りを反映する）
	/// </summary>
	/// <param name="outIsStep">コマ送りのフレームなら true</param>
	/// <returns>このフレームでゲームを進めるなら true</returns>
	static bool ShouldUpdateGame(bool& outIsStep);

	/// <summary>
	/// 3D のデバッグ表示（コライダ・接触・レイ・Gizmos）を描く
	/// </summary>
	/// <param name="scene">今のシーン</param>
	static void DrawWorld(Scene* scene);

	/// <summary>
	/// ImGui のウィンドウを作って描く（ScreenFlip の直前に呼ぶ）
	/// </summary>
	/// <param name="scene">今のシーン</param>
	static void DrawGUI(Scene* scene);

	/// <summary>
	/// デバッグ画面を表示しているか
	/// </summary>
	/// <returns>デバッグ画面を表示しているなら true</returns>
	static bool IsVisible();

	/// <summary>
	/// デバッグ画面の表示を切り替える
	/// </summary>
	/// <param name="isVisible">表示するか</param>
	static void SetVisible(bool isVisible);

	/// <summary>
	/// 一時停止中か
	/// </summary>
	/// <returns>一時停止中なら true</returns>
	static bool IsPaused();

	/// <summary>
	/// 一時停止を切り替える
	/// </summary>
	/// <param name="isPaused">一時停止するか</param>
	static void SetPaused(bool isPaused);

	/// <summary>
	/// インスペクタで選んでいる GameObject
	/// </summary>
	/// <returns>インスペクタで選んでいる GameObject</returns>
	static GameObject* GetSelected();

	/// <summary>
	/// インスペクタで GameObject を選ぶ
	/// </summary>
	/// <param name="gameObject">選ぶ GameObject（nullptr で解除）</param>
	static void Select(GameObject* gameObject);

	/// <summary>
	/// デバッグ表示の設定
	/// </summary>
	/// <returns>デバッグ表示の設定</returns>
	static DebugDrawSettings& GetDrawSettings();

private:
	// フレーム時間のグラフに残す数
	static constexpr int FRAME_HISTORY_COUNT = 180;

	/// <summary>
	/// メニューバー
	/// </summary>
	/// <param name="scene">今のシーン</param>
	static void DrawMenuBar(Scene* scene);

	/// <summary>
	/// 統計ウィンドウ
	/// </summary>
	/// <param name="scene">今のシーン</param>
	static void DrawStatsWindow(Scene* scene);

	/// <summary>
	/// デバッグ表示の設定ウィンドウ
	/// </summary>
	static void DrawDebugDrawWindow();

	/// <summary>
	/// 物理設定ウィンドウ（重力・レイヤー衝突表）
	/// </summary>
	static void DrawPhysicsWindow();

	/// <summary>
	/// 画面右上の小さな表示（FPS・一時停止中など）
	/// </summary>
	static void DrawOverlay();

	/// <summary>
	/// 一時停止中の表示（デバッグ画面を閉じているとき用。DxLib で描く）
	/// </summary>
	static void DrawPauseText();

	/// <summary>
	/// コライダを描く
	/// </summary>
	static void DrawColliders();

	/// <summary>
	/// CharacterController の接触点と法線を描く
	/// </summary>
	static void DrawContacts();

	/// <summary>
	/// レイキャストの記録を描く
	/// </summary>
	static void DrawCasts();

	/// <summary>
	/// BVH の箱を描く（浅い所ほど薄く、葉は濃く）
	/// </summary>
	/// <param name="tree">BVH</param>
	/// <param name="color">色</param>
	static void DrawTree(const DynamicAabbTree& tree, const Color& color);

	/// <summary>
	/// 描画の世界のデバッグ表示（BVH・映っている箱・止めた視錐台）
	/// </summary>
	/// <param name="scene">シーン</param>
	static void DrawRenderWorld(Scene* scene);

	static bool isVisible_;
	static bool isPaused_;
	static bool isStepRequested_;
	static GameObject* selected_;
	static DebugDrawSettings drawSettings_;

	static bool showHierarchy_;
	static bool showInspector_;
	static bool showStats_;
	static bool showDebugDraw_;
	static bool showPhysics_;
	static bool showLog_;
	static bool showShaders_;
	static bool showDemo_;

	static std::array<float, FRAME_HISTORY_COUNT> frameTimes_;
	static int frameTimeIndex_;
};

#endif
