#pragma once

#include <functional>
#include <string>
#include "Engine/Core/Screen.h"
#include "Engine/Input/InputBinding.h"
#include "Engine/Scene/Component.h"

class UIMenu;
class Scene;
class Transform;
struct GameSettings;

// 設定画面（タイトルとポーズの両方から開く）
// 見た目と操作は UIMenu に任せ、ここは「どんな項目があり、選んだら設定をどう変えるか」だけを書く。
// 値は SettingsManager の設定を直接読み書きし、変えたらすぐ反映する。閉じるときにファイルへ保存する。
// ただし解像度と画面モードは、選ぶたびに画面を作り直すと重くちらつくので、「適用」を選んだときに反映する。
class SettingsMenu : public Component
{
public:
	// パネルの大きさ（基準解像度の単位）
	static constexpr float PANEL_WIDTH = 1000.0f;
	static constexpr float PANEL_HEIGHT = 620.0f;

	// 描く順番（ほかの UI より上）
	static constexpr int SORTING_ORDER = 200;

	/// <summary>
	/// 設定画面を作る（UIMenu と効果音を付けたオブジェクトを作り、最初は閉じておく）
	/// </summary>
	/// <param name="scene">作るシーン</param>
	/// <param name="parent">親（nullptr なら親なし）</param>
	/// <returns>設定画面</returns>
	static SettingsMenu* Create(Scene& scene, Transform* parent);

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="menu">表示に使うメニュー</param>
	explicit SettingsMenu(UIMenu* menu);

	const char* GetTypeName() const override;
	void Update() override;

	/// <summary>
	/// 開く
	/// </summary>
	/// <param name="onClosed">閉じたときの処理（開いた側に戻るため）</param>
	void Open(std::function<void()> onClosed);

	/// <summary>
	/// 閉じる（設定を保存する）
	/// </summary>
	void Close();

	/// <summary>
	/// 開いているか
	/// </summary>
	/// <returns>開いていれば true</returns>
	bool IsOpen() const;

private:
	/// <summary>
	/// 項目を並べる
	/// </summary>
	void BuildItems();

	/// <summary>
	/// サウンドのページを作る
	/// </summary>
	void BuildSoundPage();

	/// <summary>
	/// 画面のページを作る
	/// </summary>
	void BuildDisplayPage();

	/// <summary>
	/// カメラのページを作る
	/// </summary>
	void BuildCameraPage();

	/// <summary>
	/// キー割り当てのページを作る
	/// </summary>
	/// <param name="title">ページの名前</param>
	/// <param name="device">機器</param>
	void BuildBindingPage(const std::string& title, INPUT_DEVICE device);

	/// <summary>
	/// 設定を変えて反映する
	/// </summary>
	/// <param name="edit">変え方</param>
	void Edit(const std::function<void(GameSettings&)>& edit);

	/// <summary>
	/// キー・ボタンを待ち始める
	/// </summary>
	/// <param name="actionName">割り当てる操作</param>
	/// <param name="device">機器</param>
	void BeginRebind(const std::string& actionName, INPUT_DEVICE device);

	/// <summary>
	/// キー・ボタンを待つのをやめる
	/// </summary>
	void EndRebind();

	/// <summary>
	/// 押されたキー・ボタンを待つ（待っている間、毎フレーム呼ぶ）
	/// </summary>
	void UpdateRebind();

	/// <summary>
	/// 選んだ解像度・画面モードが、今の画面と違うか
	/// </summary>
	/// <returns>違えば true</returns>
	bool HasPendingDisplayChange() const;

	UIMenu* menu_ = nullptr;
	std::function<void()> onClosed_;
	bool isOpen_ = false;

	// 選んでいるがまだ適用していない解像度・画面モード
	Resolution pendingResolution_;
	bool isPendingFullScreen_ = false;

	// キーコンフィグで次のキーを待っている操作
	bool isRebinding_ = false;
	bool isRebindArmed_ = false;
	std::string rebindAction_;
	INPUT_DEVICE rebindDevice_ = INPUT_DEVICE::KEYBOARD;
};
