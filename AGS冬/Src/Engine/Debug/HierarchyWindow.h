#pragma once

#include "Engine/Core/EngineConfig.h"

#ifdef USE_DEBUG_TOOLS

class Scene;
class GameObject;
class Transform;

// ヒエラルキーウィンドウ（シーン内の GameObject を親子のツリーで表示する）
class HierarchyWindow
{
public:
	/// <summary>
	/// ウィンドウを描く
	/// </summary>
	/// <param name="scene">表示するシーン</param>
	/// <param name="selected">選択中の GameObject（クリックで書き換わる）</param>
	/// <param name="isOpen">ウィンドウを開いているか（× で false になる）</param>
	static void Draw(Scene* scene, GameObject*& selected, bool* isOpen);

private:
	/// <summary>
	/// 1 つの GameObject と、その子を描く
	/// </summary>
	/// <param name="transform">描く GameObject の Transform</param>
	/// <param name="selected">選択中の GameObject</param>
	static void DrawNode(Transform* transform, GameObject*& selected);
};

#endif
