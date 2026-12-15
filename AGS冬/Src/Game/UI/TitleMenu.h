#pragma once

#include <vector>
#include "Engine/Scene/Component.h"
#include "Engine/UI/UIMenu.h"

class Scene;
class SettingsMenu;
class Text;
class Transform;

// タイトル画面のメニュー（GAME START・OPTION・EXIT）
// 見た目は旧版のまま：画面の右に英字が縦に並び、選んでいる項目だけ黄色になる（枠や背景は無し）。
// 操作は新しい仕組み（UINavigation：キーボード・パッド・マウス）で受ける。設定画面はポーズと同じ SettingsMenu を使う。
class TitleMenu : public Component
{
public:
	/// <summary>
	/// タイトルメニューを作る（設定画面も一緒に作る）
	/// </summary>
	/// <param name="scene">作るシーン</param>
	/// <param name="parent">親（nullptr なら親なし）</param>
	/// <returns>タイトルメニュー</returns>
	static TitleMenu* Create(Scene& scene, Transform* parent);

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="items">項目の文字（上から GAME START・OPTION・EXIT）</param>
	/// <param name="settingsMenu">設定画面</param>
	/// <param name="sounds">メニューの効果音</param>
	TitleMenu(const std::vector<Text*>& items, SettingsMenu* settingsMenu, const UIMenuSounds& sounds);

	const char* GetTypeName() const override;
	void Start() override;
	void Update() override;

private:
	// 項目
	enum class ITEM
	{
		GAME_START,
		OPTION,
		EXIT,
		COUNT,
	};

	// 項目の位置と大きさ（基準解像度の単位。旧版の 1920×1080 での位置 (1270, 270 + 200i) を 720 の高さに直したもの）
	static constexpr float ITEM_LEFT = 846.7f;
	static constexpr float ITEM_TOP = 180.0f;
	static constexpr float ITEM_SPACING = 133.3f;
	static constexpr float ITEM_WIDTH = 420.0f;
	static constexpr float ITEM_HEIGHT = 70.0f;

	// 文字の大きさ（旧版の 80 を 720 の高さに直したもの）
	static constexpr int ITEM_FONT_SIZE = 53;

	// ゲームへ切り替えるときのフェードの時間（秒）
	static constexpr float FADE_DURATION = 0.5f;

	/// <summary>
	/// 選んでいる項目を変える
	/// </summary>
	/// <param name="index">項目の番号</param>
	/// <param name="isPlaySound">カーソルの音を鳴らすか</param>
	void Select(int index, bool isPlaySound);

	/// <summary>
	/// 選んでいる項目を決定する
	/// </summary>
	void Submit();

	/// <summary>
	/// マウスが乗っている項目を探す
	/// </summary>
	/// <returns>項目の番号（どれにも乗っていなければ -1）</returns>
	int FindHoveredItem() const;

	/// <summary>
	/// 項目の色を選んでいるかどうかに合わせる
	/// </summary>
	void RefreshColors();

	/// <summary>
	/// 項目を見せる / 隠す（設定画面を開いている間は隠す）
	/// </summary>
	/// <param name="isVisible">見せるなら true</param>
	void SetItemsVisible(bool isVisible);

	std::vector<Text*> items_;
	SettingsMenu* settingsMenu_ = nullptr;
	UIMenuSounds sounds_;
	int selected_ = 0;
	bool isLocked_ = false;			// 決定した後（フェード中）・設定画面を開いている間は操作を受けない
};
