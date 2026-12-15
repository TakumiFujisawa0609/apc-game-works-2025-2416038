#include "Game/UI/TitleMenu.h"

#include "Engine/Audio/AudioSource.h"
#include "Engine/Core/Application.h"
#include "Engine/Core/Cursor.h"
#include "Engine/Core/Input.h"
#include "Engine/Math/Color.h"
#include "Engine/Math/Vector2.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/SceneManager.h"
#include "Engine/Scene/Transform.h"
#include "Engine/UI/Text.h"
#include "Engine/UI/UINavigation.h"
#include "Game/Audio/GameAudio.h"
#include "Game/Scene/GameScene.h"
#include "Game/UI/GameFont.h"
#include "Game/UI/SettingsMenu.h"

namespace
{
	// 項目の文字（旧版は GAME START / TUTORIAL / EXIT。チュートリアルを外し、設定を入れた）
	const char* const ITEM_LABELS[] = { "GAME START", "OPTION", "EXIT" };

	// 項目の色（旧版と同じ：選んでいる項目は黄色、ほかは白）
	const Color SELECTED_COLOR = Color(1.0f, 1.0f, 0.0f);
	const Color NORMAL_COLOR = Color::WHITE;

	// マウスの左ボタン
	constexpr int MOUSE_LEFT = 0;
}

TitleMenu* TitleMenu::Create(Scene& scene, Transform* parent)
{
	GameObject* owner = scene.CreateGameObject("Title Menu");
	if (parent != nullptr)
	{
		owner->GetTransform()->SetParent(parent, false);
	}

	std::vector<Text*> items;
	for (int i = 0; i < static_cast<int>(ITEM::COUNT); ++i)
	{
		GameObject* itemObject = scene.CreateGameObject(std::string("Item ") + ITEM_LABELS[i]);
		itemObject->GetTransform()->SetParent(owner->GetTransform(), false);
		Text* text = itemObject->AddComponent<Text>(ITEM_LABELS[i], ITEM_FONT_SIZE);
		text->SetFontName(GameFont::GetDisplayFontName());
		text->SetFontThickness(GameFont::DISPLAY_FONT_THICKNESS);
		text->SetAlignment(TEXT_ALIGNMENT::LEFT);
		text->SetAnchor(Vector2(0.0f, 1.0f));
		text->SetPivot(Vector2(0.0f, 1.0f));
		text->SetAnchoredPosition(Vector2(ITEM_LEFT, -(ITEM_TOP + ITEM_SPACING * static_cast<float>(i))));
		text->SetSize(Vector2(ITEM_WIDTH, ITEM_HEIGHT));
		items.push_back(text);
	}

	SettingsMenu* settingsMenu = SettingsMenu::Create(scene, parent);
	const UIMenuSounds sounds = GameAudio::CreateMenuSounds(owner);
	return owner->AddComponent<TitleMenu>(items, settingsMenu, sounds);
}

TitleMenu::TitleMenu(const std::vector<Text*>& items, SettingsMenu* settingsMenu, const UIMenuSounds& sounds)
	: items_(items)
	, settingsMenu_(settingsMenu)
	, sounds_(sounds)
{
}

const char* TitleMenu::GetTypeName() const
{
	return "TitleMenu";
}

void TitleMenu::Start()
{
	// ゲーム中にロックしたカーソルを戻す
	Cursor::SetLockState(CURSOR_LOCK_MODE::NONE);
	Select(static_cast<int>(ITEM::GAME_START), false);
}

void TitleMenu::Update()
{
	if (isLocked_ || SceneManager::IsTransitioning())
	{
		return;
	}

	if (UINavigation::IsUp())
	{
		UINavigation::Consume();
		Select((selected_ + static_cast<int>(ITEM::COUNT) - 1) % static_cast<int>(ITEM::COUNT), true);
	}
	else if (UINavigation::IsDown())
	{
		UINavigation::Consume();
		Select((selected_ + 1) % static_cast<int>(ITEM::COUNT), true);
	}

	// マウス：動かしたときだけ、乗っている項目を選ぶ（キーで選んだ項目を、止まっているマウスで上書きしない）
	const int hovered = FindHoveredItem();
	if (hovered >= 0 && Input::GetMouseDelta().SqrMagnitude() > 0.0f && hovered != selected_)
	{
		Select(hovered, true);
	}

	if (UINavigation::IsSubmit() || (hovered >= 0 && Input::GetMouseButtonDown(MOUSE_LEFT)))
	{
		UINavigation::Consume();
		if (hovered >= 0 && Input::GetMouseButtonDown(MOUSE_LEFT))
		{
			selected_ = hovered;
		}
		Submit();
	}
}

void TitleMenu::Select(int index, bool isPlaySound)
{
	selected_ = index;
	RefreshColors();
	if (isPlaySound && sounds_.source != nullptr)
	{
		sounds_.source->PlayOneShot(sounds_.move);
	}
}

void TitleMenu::Submit()
{
	if (sounds_.source != nullptr)
	{
		sounds_.source->PlayOneShot(sounds_.submit);
	}
	switch (static_cast<ITEM>(selected_))
	{
	case ITEM::GAME_START:
		// フェードの間に 2 回押されないよう、操作を止める
		isLocked_ = true;
		SceneManager::LoadScene(GameScene::NAME, FADE_DURATION);
		break;

	case ITEM::OPTION:
		isLocked_ = true;
		SetItemsVisible(false);
		settingsMenu_->Open([this]()
		{
			isLocked_ = false;
			SetItemsVisible(true);
		});
		break;

	case ITEM::EXIT:
		Application::Quit();
		break;

	case ITEM::COUNT:
		break;
	}
}

int TitleMenu::FindHoveredItem() const
{
	const Vector2 mouse = Input::GetMousePosition();
	for (int i = 0; i < static_cast<int>(items_.size()); ++i)
	{
		float left = 0.0f;
		float top = 0.0f;
		float width = 0.0f;
		float height = 0.0f;
		items_[i]->GetScreenRect(left, top, width, height);
		if (mouse.x >= left && mouse.x < left + width && mouse.y >= top && mouse.y < top + height)
		{
			return i;
		}
	}
	return -1;
}

void TitleMenu::RefreshColors()
{
	for (int i = 0; i < static_cast<int>(items_.size()); ++i)
	{
		items_[i]->SetColor(i == selected_ ? SELECTED_COLOR : NORMAL_COLOR);
	}
}

void TitleMenu::SetItemsVisible(bool isVisible)
{
	for (Text* item : items_)
	{
		item->SetEnabled(isVisible);
	}
}
