#pragma once

#include <array>
#include <string>
#include <vector>
#include <nlohmann/json_fwd.hpp>
#include "Engine/Input/InputBinding.h"

// 操作（アクション）とキー・ボタンの対応表（Unity の Input System の InputActionMap 相当）
// ゲームは「Jump が押されたか」のように操作の名前で問い合わせ、どのキーかは知らない。
// だから割り当てを変える（キーコンフィグ）だけで、操作を読む側のコードは変わらない。
//   ・1 つの操作に、キーボードのキーとパッドのボタンを 1 つずつ割り当てる
//   ・表ごとに有効 / 無効を切り替えられる（ポーズ中はゲーム操作の表を無効にする、など）
//   ・割り当ては JSON に保存・読み込みできる
class InputActionMap
{
public:
	// 操作 1 つ分
	struct Action
	{
		std::string name;												// 名前（プログラムと保存で使う）
		std::string displayName;										// 表示名（キーコンフィグの画面に出す）
		std::array<int, static_cast<size_t>(INPUT_DEVICE::COUNT)> bindings;	// 機器ごとの割り当て
		std::array<int, static_cast<size_t>(INPUT_DEVICE::COUNT)> defaults;	// 機器ごとの初期の割り当て
	};

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="name">表の名前（"Player" など）</param>
	explicit InputActionMap(const std::string& name);

	/// <summary>
	/// 操作を足す
	/// </summary>
	/// <param name="name">名前</param>
	/// <param name="displayName">表示名</param>
	/// <param name="defaultKey">初期のキー（KEY_INPUT_*。無しなら UNBOUND_INPUT）</param>
	/// <param name="defaultPadButton">初期のパッドのボタン（XINPUT_BUTTON_*。無しなら UNBOUND_INPUT）</param>
	void AddAction(const std::string& name, const std::string& displayName, int defaultKey, int defaultPadButton);

	/// <summary>
	/// 押されているか（無効な表なら常に false）
	/// </summary>
	/// <param name="name">操作の名前</param>
	/// <returns>押されていれば true</returns>
	bool IsPressed(const std::string& name) const;

	/// <summary>
	/// 押された瞬間か（無効な表なら常に false）
	/// </summary>
	/// <param name="name">操作の名前</param>
	/// <returns>押された瞬間なら true</returns>
	bool WasPressed(const std::string& name) const;

	/// <summary>
	/// 割り当てを求める
	/// </summary>
	/// <param name="name">操作の名前</param>
	/// <param name="device">機器</param>
	/// <returns>キー・ボタンの番号（無ければ UNBOUND_INPUT）</returns>
	int GetBinding(const std::string& name, INPUT_DEVICE device) const;

	/// <summary>
	/// 割り当てを変える。同じキーを別の操作が使っていたら、その操作と入れ替える（2 つの操作が同じキーにならないように）
	/// </summary>
	/// <param name="name">操作の名前</param>
	/// <param name="device">機器</param>
	/// <param name="code">キー・ボタンの番号</param>
	void SetBinding(const std::string& name, INPUT_DEVICE device, int code);

	/// <summary>
	/// 全部の割り当てを初期に戻す
	/// </summary>
	void ResetToDefault();

	/// <summary>
	/// 操作の一覧（キーコンフィグの画面を作るとき用）
	/// </summary>
	/// <returns>操作の一覧（足した順）</returns>
	const std::vector<Action>& GetActions() const;

	/// <summary>
	/// 有効か切り替える
	/// </summary>
	/// <param name="isEnabled">有効にするなら true</param>
	void SetEnabled(bool isEnabled);

	/// <summary>
	/// 有効か
	/// </summary>
	/// <returns>有効なら true</returns>
	bool IsEnabled() const;

	/// <summary>
	/// 割り当ての版番号（割り当てが変わるたびに増える。操作説明の文字を作り直すとき用）
	/// </summary>
	/// <returns>版番号</returns>
	int GetVersion() const;

	/// <summary>
	/// 割り当てを JSON にする
	/// </summary>
	/// <param name="json">書き込む先</param>
	void ToJson(nlohmann::json& json) const;

	/// <summary>
	/// JSON から割り当てを読む（知らない操作・機器は無視する）
	/// </summary>
	/// <param name="json">読む元</param>
	void FromJson(const nlohmann::json& json);

private:
	/// <summary>
	/// 名前から操作を探す
	/// </summary>
	/// <param name="name">操作の名前</param>
	/// <returns>操作（無ければ nullptr）</returns>
	const Action* Find(const std::string& name) const;

	/// <summary>
	/// 名前から操作を探す（書き換え用）
	/// </summary>
	/// <param name="name">操作の名前</param>
	/// <returns>操作（無ければ nullptr）</returns>
	Action* Find(const std::string& name);

	std::string name_;
	std::vector<Action> actions_;
	bool isEnabled_ = true;
	int version_ = 0;
};
