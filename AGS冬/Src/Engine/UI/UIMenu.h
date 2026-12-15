#pragma once

#include <functional>
#include <string>
#include <vector>
#include "Engine/Math/Color.h"
#include "Engine/UI/UIElement.h"

class AudioClip;
class AudioSource;

// メニューの効果音
struct UIMenuSounds
{
	AudioSource* source = nullptr;	// 鳴らす音源（無ければ鳴らさない）
	AudioClip* move = nullptr;		// 選択を動かしたとき・値を変えたとき
	AudioClip* submit = nullptr;	// 決定したとき
	AudioClip* cancel = nullptr;	// 戻ったとき
};

// 縦に項目が並ぶメニュー（ポーズ・設定・タイトルで共通に使う UI 部品）
//   ・ページ（タブ）を複数持てる。2 ページ以上なら上にタブを出し、Q/E・LB/RB・クリックで切り替える
//   ・項目は「ボタン（決定で何かする）」と「値を選ぶ項目（←→ で値を変える）」の 2 種類。
//     値は表示のたびに getValue で読むので、メニューは設定の中身を持たない（設定の本体は 1 か所だけ）
//   ・キーボード / パッド（UINavigation）とマウスで操作できる
// 何の項目を並べるかは使う側（PauseMenu・SettingsMenu など）が決める。UIMenu は並べ方と操作だけを受け持つ。
class UIMenu : public UIElement
{
public:
	// 項目 1 つ
	struct Item
	{
		std::string label;										// 左に出す名前
		std::string description;								// 選んでいるときに下に出す説明
		std::function<std::string()> getValue;					// 右に出す値（無ければ出さない）
		std::function<void()> onSubmit;							// 決定したとき（無ければ何もしない）
		std::function<void(int)> onChange;						// ←→ で値を変えたとき（-1 か +1。無ければ ←→ は効かない）
	};

	// 1 行の高さ（基準解像度の単位）
	static constexpr float ITEM_HEIGHT = 46.0f;

	/// <summary>
	/// ボタンの項目を作る
	/// </summary>
	/// <param name="label">名前</param>
	/// <param name="onSubmit">決定したとき</param>
	/// <param name="description">説明</param>
	/// <returns>項目</returns>
	static Item MakeButton(const std::string& label, std::function<void()> onSubmit, const std::string& description = "");

	/// <summary>
	/// 値を選ぶ項目を作る（決定でも次の値へ進む）
	/// </summary>
	/// <param name="label">名前</param>
	/// <param name="getValue">今の値の表示</param>
	/// <param name="onChange">値を変えたとき（-1 か +1）</param>
	/// <param name="description">説明</param>
	/// <returns>項目</returns>
	static Item MakeSelector(const std::string& label, std::function<std::string()> getValue, std::function<void(int)> onChange, const std::string& description = "");

	const char* GetTypeName() const override;
	void Update() override;
	void RenderUI() override;

	/// <summary>
	/// ページを足す
	/// </summary>
	/// <param name="title">ページの名前（タブに出す）</param>
	/// <returns>ページの番号</returns>
	int AddPage(const std::string& title);

	/// <summary>
	/// 項目を足す
	/// </summary>
	/// <param name="page">ページの番号</param>
	/// <param name="item">項目</param>
	void AddItem(int page, const Item& item);

	/// <summary>
	/// メニューの見出しを設定する（ページの上に出す）
	/// </summary>
	/// <param name="title">見出し</param>
	void SetTitle(const std::string& title);

	/// <summary>
	/// 下に出す操作の案内を設定する（空なら標準の案内）
	/// </summary>
	/// <param name="hintText">案内</param>
	void SetHintText(const std::string& hintText);

	/// <summary>
	/// 戻る（Esc / B）が押されたときの処理を設定する
	/// </summary>
	/// <param name="onCancel">処理</param>
	void SetOnCancel(std::function<void()> onCancel);

	/// <summary>
	/// 効果音を設定する
	/// </summary>
	/// <param name="sounds">効果音</param>
	void SetSounds(const UIMenuSounds& sounds);

	/// <summary>
	/// 画面全体を暗くする色を設定する（透明なら暗くしない）
	/// </summary>
	/// <param name="color">色</param>
	void SetBackdropColor(const Color& color);

	/// <summary>
	/// 操作を受け付けるか設定する（キーコンフィグで次のキーを待つ間などは止める）
	/// </summary>
	/// <param name="isInteractable">受け付けるなら true</param>
	void SetInteractable(bool isInteractable);

	/// <summary>
	/// 選択を最初の項目・最初のページに戻す（開き直すとき用）
	/// </summary>
	void ResetSelection();

	/// <summary>
	/// 今のページの番号
	/// </summary>
	/// <returns>ページの番号</returns>
	int GetCurrentPage() const;

	/// <summary>
	/// 効果音を鳴らす（使う側が独自の操作をしたとき用）
	/// </summary>
	/// <param name="clip">鳴らす音</param>
	void PlayMenuSound(AudioClip* clip) const;

	/// <summary>
	/// 効果音
	/// </summary>
	/// <returns>効果音</returns>
	const UIMenuSounds& GetSounds() const;

private:
	// ページ 1 つ
	struct Page
	{
		std::string title;			// 名前
		std::vector<Item> items;	// 項目
		int selected = 0;			// 選んでいる項目
		int scroll = 0;				// 一番上に見えている項目
	};

	// 画面上の位置（ピクセル）
	struct Layout
	{
		float left = 0.0f;			// パネルの左
		float top = 0.0f;			// パネルの上
		float width = 0.0f;			// パネルの幅
		float height = 0.0f;		// パネルの高さ
		float scale = 1.0f;			// 拡大率
		float tabTop = 0.0f;		// タブの上
		float tabHeight = 0.0f;		// タブの高さ
		float listTop = 0.0f;		// 項目の並びの上
		float itemHeight = 0.0f;	// 1 行の高さ
		int visibleCount = 0;		// 見える行の数
	};

	/// <summary>
	/// 画面上の位置を求める
	/// </summary>
	/// <returns>位置</returns>
	Layout ComputeLayout() const;

	/// <summary>
	/// キーボード・パッドの操作
	/// </summary>
	void HandleNavigation();

	/// <summary>
	/// マウスの操作
	/// </summary>
	void HandleMouse();

	/// <summary>
	/// 選択を動かす
	/// </summary>
	/// <param name="delta">動かす量（-1 か +1）</param>
	void MoveSelection(int delta);

	/// <summary>
	/// ページを切り替える
	/// </summary>
	/// <param name="delta">動かす量（-1 か +1）</param>
	void ChangePage(int delta);

	/// <summary>
	/// 選んでいる項目を決定する
	/// </summary>
	void Submit();

	/// <summary>
	/// 選んでいる項目の値を変える
	/// </summary>
	/// <param name="delta">-1 か +1</param>
	void ChangeValue(int delta);

	/// <summary>
	/// 選んでいる項目が見えるようにスクロールを直す
	/// </summary>
	/// <param name="visibleCount">見える行の数</param>
	void ClampScroll(int visibleCount);

	/// <summary>
	/// 今のページ
	/// </summary>
	/// <returns>ページ（無ければ nullptr）</returns>
	Page* GetPage();

	std::string title_;
	std::string hintText_;
	std::vector<Page> pages_;
	int currentPage_ = 0;
	std::function<void()> onCancel_;
	UIMenuSounds sounds_;
	Color backdropColor_ = Color(0.0f, 0.0f, 0.0f, 0.0f);
	bool isInteractable_ = true;
	float lastMouseX_ = -1.0f;
	float lastMouseY_ = -1.0f;
	bool isMouseActive_ = false;
};
