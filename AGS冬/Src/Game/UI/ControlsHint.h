#pragma once

#include "Engine/Scene/Component.h"

class Text;

// 画面下の操作説明（今のキーの割り当てから文字を作る）
// キーコンフィグで割り当てが変わったら作り直す（InputActionMap の版番号を見る）。
class ControlsHint : public Component
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="text">書き込む文字</param>
	explicit ControlsHint(Text* text);

	const char* GetTypeName() const override;
	void Update() override;

private:
	/// <summary>
	/// 文字を作り直す
	/// </summary>
	void Rebuild();

	Text* text_ = nullptr;
	int builtVersion_ = -1;
};
