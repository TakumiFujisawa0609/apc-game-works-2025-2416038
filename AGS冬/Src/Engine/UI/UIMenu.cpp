#include "Engine/UI/UIMenu.h"

#include <algorithm>
#include <DxLib.h>
#include "Engine/Audio/AudioSource.h"
#include "Engine/Core/Cursor.h"
#include "Engine/Core/Input.h"
#include "Engine/UI/UIDraw.h"
#include "Engine/UI/UINavigation.h"

namespace
{
	// 見出しの高さ（基準解像度の単位。以下同じ）
	constexpr float TITLE_HEIGHT = 72.0f;
	// タブの高さ
	constexpr float TAB_HEIGHT = 44.0f;
	// 下の説明と操作の案内の高さ
	constexpr float FOOTER_HEIGHT = 76.0f;
	// 左右の余白
	constexpr float PADDING = 32.0f;
	// 開いた後、マウスで選べるようになるまでに動かす距離（ピクセル）
	constexpr float MOUSE_ACTIVATE_DISTANCE = 8.0f;
	// 値を出す欄の幅（パネルの幅に対する割合）
	constexpr float VALUE_AREA_RATE = 0.42f;

	const Color PANEL_COLOR(0.05f, 0.07f, 0.11f, 0.92f);
	const Color HIGHLIGHT_COLOR(0.22f, 0.50f, 0.92f, 0.85f);
	const Color TAB_COLOR(0.15f, 0.18f, 0.25f, 0.9f);
	const Color TEXT_COLOR(1.0f, 1.0f, 1.0f);
	const Color SUB_TEXT_COLOR(0.72f, 0.76f, 0.84f);
	const Color VALUE_COLOR(1.0f, 0.88f, 0.45f);

	/// <summary>
	/// 文字の見た目を作る
	/// </summary>
	/// <param name="fontSize">大きさ</param>
	/// <param name="color">色</param>
	/// <param name="alignment">揃え方</param>
	/// <returns>見た目</returns>
	TextStyle MakeStyle(int fontSize, const Color& color, TEXT_ALIGNMENT alignment)
	{
		TextStyle style;
		style.fontSize = fontSize;
		style.color = color;
		style.alignment = alignment;
		return style;
	}
}

UIMenu::Item UIMenu::MakeButton(const std::string& label, std::function<void()> onSubmit, const std::string& description)
{
	Item item;
	item.label = label;
	item.description = description;
	item.onSubmit = std::move(onSubmit);
	return item;
}

UIMenu::Item UIMenu::MakeSelector(const std::string& label, std::function<std::string()> getValue, std::function<void(int)> onChange, const std::string& description)
{
	Item item;
	item.label = label;
	item.description = description;
	item.getValue = std::move(getValue);
	item.onChange = std::move(onChange);
	return item;
}

const char* UIMenu::GetTypeName() const
{
	return "UIMenu";
}

void UIMenu::Update()
{
	if (!isInteractable_ || pages_.empty())
	{
		return;
	}
	HandleMouse();
	HandleNavigation();
}

void UIMenu::RenderUI()
{
	const Layout layout = ComputeLayout();
	const float scale = layout.scale;

	// 画面全体を暗くする
	if (backdropColor_.a > 0.0f)
	{
		int screenWidth = 0;
		int screenHeight = 0;
		GetDrawScreenSize(&screenWidth, &screenHeight);
		UIDraw::DrawRect(0.0f, 0.0f, static_cast<float>(screenWidth), static_cast<float>(screenHeight), backdropColor_);
	}
	UIDraw::DrawRect(layout.left, layout.top, layout.width, layout.height, PANEL_COLOR);

	// 見出し
	const std::string title = title_.empty() && !pages_.empty() ? pages_[currentPage_].title : title_;
	UIDraw::DrawTextInRect(title, layout.left, layout.top, layout.width, TITLE_HEIGHT * scale, MakeStyle(34, TEXT_COLOR, TEXT_ALIGNMENT::CENTER));

	// タブ
	if (pages_.size() > 1)
	{
		const float tabWidth = (layout.width - PADDING * 2.0f * scale) / static_cast<float>(pages_.size());
		for (size_t i = 0; i < pages_.size(); ++i)
		{
			const float tabLeft = layout.left + PADDING * scale + tabWidth * static_cast<float>(i);
			const bool isCurrent = static_cast<int>(i) == currentPage_;
			UIDraw::DrawRect(tabLeft + 2.0f * scale, layout.tabTop, tabWidth - 4.0f * scale, layout.tabHeight, isCurrent ? HIGHLIGHT_COLOR : TAB_COLOR);
			UIDraw::DrawTextInRect(pages_[i].title, tabLeft, layout.tabTop, tabWidth, layout.tabHeight,
				MakeStyle(22, isCurrent ? TEXT_COLOR : SUB_TEXT_COLOR, TEXT_ALIGNMENT::CENTER));
		}
	}

	if (pages_.empty())
	{
		return;
	}

	// 項目
	const Page& page = pages_[currentPage_];
	const float rowLeft = layout.left + PADDING * scale;
	const float rowWidth = layout.width - PADDING * 2.0f * scale;
	const float valueWidth = layout.width * VALUE_AREA_RATE;
	const float valueLeft = rowLeft + rowWidth - valueWidth;
	const int end = (std::min)(static_cast<int>(page.items.size()), page.scroll + layout.visibleCount);
	for (int i = page.scroll; i < end; ++i)
	{
		const Item& item = page.items[i];
		const float rowTop = layout.listTop + layout.itemHeight * static_cast<float>(i - page.scroll);
		const bool isSelected = i == page.selected;
		if (isSelected)
		{
			UIDraw::DrawRect(rowLeft, rowTop + 2.0f * scale, rowWidth, layout.itemHeight - 4.0f * scale, HIGHLIGHT_COLOR);
		}
		if (item.getValue)
		{
			// 値がある項目：名前は左寄せ、値は右の欄
			UIDraw::DrawTextInRect(item.label, rowLeft + 16.0f * scale, rowTop, rowWidth - valueWidth, layout.itemHeight, MakeStyle(26, TEXT_COLOR, TEXT_ALIGNMENT::LEFT));
		}
		else
		{
			// ボタン：行の真ん中
			UIDraw::DrawTextInRect(item.label, rowLeft, rowTop, rowWidth, layout.itemHeight, MakeStyle(26, TEXT_COLOR, TEXT_ALIGNMENT::CENTER));
		}
		if (item.getValue)
		{
			std::string value = item.getValue();
			if (item.onChange)
			{
				value = "◀  " + value + "  ▶";
			}
			UIDraw::DrawTextInRect(value, valueLeft, rowTop, valueWidth - 16.0f * scale, layout.itemHeight,
				MakeStyle(26, isSelected ? TEXT_COLOR : VALUE_COLOR, TEXT_ALIGNMENT::CENTER));
		}
	}

	// スクロールできるときの印
	if (page.scroll > 0)
	{
		UIDraw::DrawTextInRect("▲", rowLeft, layout.listTop - 18.0f * scale, rowWidth, 18.0f * scale, MakeStyle(16, SUB_TEXT_COLOR, TEXT_ALIGNMENT::CENTER));
	}
	if (end < static_cast<int>(page.items.size()))
	{
		const float listBottom = layout.listTop + layout.itemHeight * static_cast<float>(layout.visibleCount);
		UIDraw::DrawTextInRect("▼", rowLeft, listBottom, rowWidth, 18.0f * scale, MakeStyle(16, SUB_TEXT_COLOR, TEXT_ALIGNMENT::CENTER));
	}

	// 説明と操作の案内
	const float footerTop = layout.top + layout.height - FOOTER_HEIGHT * scale;
	if (page.selected >= 0 && page.selected < static_cast<int>(page.items.size()))
	{
		UIDraw::DrawTextInRect(page.items[page.selected].description, rowLeft, footerTop, rowWidth, FOOTER_HEIGHT * 0.5f * scale,
			MakeStyle(20, SUB_TEXT_COLOR, TEXT_ALIGNMENT::CENTER));
	}
	std::string hint = hintText_.empty() ? "↑↓：選択　←→：変更　Enter / A：決定　Esc / B：戻る" : hintText_;
	if (hintText_.empty() && pages_.size() > 1)
	{
		hint += "　Q・E / LB・RB：タブ";
	}
	UIDraw::DrawTextInRect(hint, rowLeft, footerTop + FOOTER_HEIGHT * 0.5f * scale, rowWidth, FOOTER_HEIGHT * 0.5f * scale,
		MakeStyle(18, SUB_TEXT_COLOR, TEXT_ALIGNMENT::CENTER));
}

int UIMenu::AddPage(const std::string& title)
{
	Page page;
	page.title = title;
	pages_.push_back(page);
	return static_cast<int>(pages_.size()) - 1;
}

void UIMenu::AddItem(int page, const Item& item)
{
	if (page >= 0 && page < static_cast<int>(pages_.size()))
	{
		pages_[page].items.push_back(item);
	}
}

void UIMenu::SetTitle(const std::string& title)
{
	title_ = title;
}

void UIMenu::SetHintText(const std::string& hintText)
{
	hintText_ = hintText;
}

void UIMenu::SetOnCancel(std::function<void()> onCancel)
{
	onCancel_ = std::move(onCancel);
}

void UIMenu::SetSounds(const UIMenuSounds& sounds)
{
	sounds_ = sounds;
}

void UIMenu::SetBackdropColor(const Color& color)
{
	backdropColor_ = color;
}

void UIMenu::SetInteractable(bool isInteractable)
{
	isInteractable_ = isInteractable;
}

void UIMenu::ResetSelection()
{
	currentPage_ = 0;
	for (Page& page : pages_)
	{
		page.selected = 0;
		page.scroll = 0;
	}
	// 開いた直後は、マウスがたまたま重なっている項目を選ばない（カーソルのロックを外した直後は画面の中央にあり、
	// 真ん中の項目に重なるため）。開いたときの位置から少し動かしてから、マウスで選べるようにする
	const Vector2 mouse = Input::GetMousePosition();
	lastMouseX_ = mouse.x;
	lastMouseY_ = mouse.y;
	isMouseActive_ = false;
}

int UIMenu::GetCurrentPage() const
{
	return currentPage_;
}

void UIMenu::PlayMenuSound(AudioClip* clip) const
{
	if (sounds_.source != nullptr && clip != nullptr)
	{
		sounds_.source->PlayOneShot(clip);
	}
}

const UIMenuSounds& UIMenu::GetSounds() const
{
	return sounds_;
}

UIMenu::Layout UIMenu::ComputeLayout() const
{
	Layout layout;
	GetScreenRect(layout.left, layout.top, layout.width, layout.height);
	layout.scale = GetScale();
	layout.tabTop = layout.top + TITLE_HEIGHT * layout.scale;
	layout.tabHeight = pages_.size() > 1 ? TAB_HEIGHT * layout.scale : 0.0f;
	layout.listTop = layout.tabTop + layout.tabHeight + 16.0f * layout.scale;
	layout.itemHeight = ITEM_HEIGHT * layout.scale;
	const float listBottom = layout.top + layout.height - FOOTER_HEIGHT * layout.scale - 8.0f * layout.scale;
	layout.visibleCount = (std::max)(1, static_cast<int>((listBottom - layout.listTop) / layout.itemHeight));
	return layout;
}

void UIMenu::HandleNavigation()
{
	if (UINavigation::IsUp())
	{
		MoveSelection(-1);
	}
	else if (UINavigation::IsDown())
	{
		MoveSelection(1);
	}
	else if (UINavigation::IsLeft())
	{
		ChangeValue(-1);
	}
	else if (UINavigation::IsRight())
	{
		ChangeValue(1);
	}
	else if (UINavigation::IsPreviousTab())
	{
		ChangePage(-1);
	}
	else if (UINavigation::IsNextTab())
	{
		ChangePage(1);
	}
	else if (UINavigation::IsSubmit())
	{
		Submit();
	}
	else if (UINavigation::IsCancel())
	{
		PlayMenuSound(sounds_.cancel);
		UINavigation::Consume();
		if (onCancel_)
		{
			onCancel_();
		}
		return;
	}
	else
	{
		return;
	}
	// 受け取った入力は、ほかのメニューに渡さない
	UINavigation::Consume();
}

void UIMenu::HandleMouse()
{
	if (Cursor::IsLocked() || Input::IsMouseBlocked())
	{
		return;
	}
	const Layout layout = ComputeLayout();
	const Vector2 mouse = Input::GetMousePosition();
	const bool isClicked = Input::GetMouseButtonDown(0);
	if (!isMouseActive_)
	{
		const float dx = mouse.x - lastMouseX_;
		const float dy = mouse.y - lastMouseY_;
		if (dx * dx + dy * dy < MOUSE_ACTIVATE_DISTANCE * MOUSE_ACTIVATE_DISTANCE && !isClicked)
		{
			return;
		}
		isMouseActive_ = true;
	}
	const bool isMoved = mouse.x != lastMouseX_ || mouse.y != lastMouseY_;
	lastMouseX_ = mouse.x;
	lastMouseY_ = mouse.y;

	if (Input::GetMouseButtonDown(1))
	{
		PlayMenuSound(sounds_.cancel);
		if (onCancel_)
		{
			onCancel_();
		}
		return;
	}

	// タブ
	if (pages_.size() > 1 && isClicked)
	{
		const float tabWidth = (layout.width - PADDING * 2.0f * layout.scale) / static_cast<float>(pages_.size());
		for (size_t i = 0; i < pages_.size(); ++i)
		{
			const float tabLeft = layout.left + PADDING * layout.scale + tabWidth * static_cast<float>(i);
			if (UIDraw::Contains(mouse.x, mouse.y, tabLeft, layout.tabTop, tabWidth, layout.tabHeight))
			{
				ChangePage(static_cast<int>(i) - currentPage_);
				return;
			}
		}
	}

	// 項目（動かしたときだけ選択を合わせる。止まっているマウスがキーボードの選択を奪わないように）
	Page* page = GetPage();
	if (page == nullptr)
	{
		return;
	}
	const float rowLeft = layout.left + PADDING * layout.scale;
	const float rowWidth = layout.width - PADDING * 2.0f * layout.scale;
	const int end = (std::min)(static_cast<int>(page->items.size()), page->scroll + layout.visibleCount);
	for (int i = page->scroll; i < end; ++i)
	{
		const float rowTop = layout.listTop + layout.itemHeight * static_cast<float>(i - page->scroll);
		if (!UIDraw::Contains(mouse.x, mouse.y, rowLeft, rowTop, rowWidth, layout.itemHeight))
		{
			continue;
		}
		if ((isMoved || isClicked) && page->selected != i)
		{
			page->selected = i;
			PlayMenuSound(sounds_.move);
		}
		if (!isClicked)
		{
			return;
		}
		// 値の欄の左半分なら前の値、右半分なら次の値。それ以外は決定
		const Item& item = page->items[i];
		const float valueWidth = layout.width * VALUE_AREA_RATE;
		const float valueLeft = rowLeft + rowWidth - valueWidth;
		if (item.onChange && mouse.x >= valueLeft)
		{
			ChangeValue(mouse.x < valueLeft + valueWidth * 0.5f ? -1 : 1);
		}
		else
		{
			Submit();
		}
		return;
	}
}

void UIMenu::MoveSelection(int delta)
{
	Page* page = GetPage();
	if (page == nullptr || page->items.empty())
	{
		return;
	}
	const int count = static_cast<int>(page->items.size());
	page->selected = (page->selected + delta + count) % count;
	ClampScroll(ComputeLayout().visibleCount);
	PlayMenuSound(sounds_.move);
}

void UIMenu::ChangePage(int delta)
{
	if (pages_.size() < 2 || delta == 0)
	{
		return;
	}
	const int count = static_cast<int>(pages_.size());
	currentPage_ = (currentPage_ + delta % count + count) % count;
	PlayMenuSound(sounds_.move);
}

void UIMenu::Submit()
{
	Page* page = GetPage();
	if (page == nullptr || page->selected < 0 || page->selected >= static_cast<int>(page->items.size()))
	{
		return;
	}
	const Item& item = page->items[page->selected];
	if (item.onSubmit)
	{
		PlayMenuSound(sounds_.submit);
		// 処理の中でメニューが閉じられても困らないよう、コピーしてから呼ぶ
		const std::function<void()> onSubmit = item.onSubmit;
		onSubmit();
	}
	else if (item.onChange)
	{
		// 値を選ぶ項目は、決定で次の値へ進む
		ChangeValue(1);
	}
}

void UIMenu::ChangeValue(int delta)
{
	Page* page = GetPage();
	if (page == nullptr || page->selected < 0 || page->selected >= static_cast<int>(page->items.size()))
	{
		return;
	}
	const Item& item = page->items[page->selected];
	if (item.onChange)
	{
		PlayMenuSound(sounds_.move);
		const std::function<void(int)> onChange = item.onChange;
		onChange(delta);
	}
}

void UIMenu::ClampScroll(int visibleCount)
{
	Page* page = GetPage();
	if (page == nullptr)
	{
		return;
	}
	if (page->selected < page->scroll)
	{
		page->scroll = page->selected;
	}
	else if (page->selected >= page->scroll + visibleCount)
	{
		page->scroll = page->selected - visibleCount + 1;
	}
}

UIMenu::Page* UIMenu::GetPage()
{
	if (currentPage_ < 0 || currentPage_ >= static_cast<int>(pages_.size()))
	{
		return nullptr;
	}
	return &pages_[currentPage_];
}
