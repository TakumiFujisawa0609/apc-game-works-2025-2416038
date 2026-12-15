#pragma once

#include "Engine/Core/EngineConfig.h"

#ifdef USE_DEBUG_TOOLS

class GameObject;

// インスペクタウィンドウ（選んだ GameObject の情報と、各コンポーネントの OnInspectorGUI を表示する）
class InspectorWindow
{
public:
	/// <summary>
	/// ウィンドウを描く
	/// </summary>
	/// <param name="selected">表示する GameObject（nullptr なら案内だけ出す）</param>
	/// <param name="isOpen">ウィンドウを開いているか（× で false になる）</param>
	static void Draw(GameObject* selected, bool* isOpen);

private:
	/// <summary>
	/// GameObject 自体の情報（名前・アクティブ・レイヤー・タグ）を描く
	/// </summary>
	/// <param name="gameObject">表示する GameObject</param>
	static void DrawHeader(GameObject* gameObject);

	/// <summary>
	/// Transform の保存のボタン（保存・保存し直す・保存を消す）を描く
	/// </summary>
	/// <param name="gameObject">表示する GameObject</param>
	static void DrawTransformSaveButtons(GameObject* gameObject);
};

#endif
