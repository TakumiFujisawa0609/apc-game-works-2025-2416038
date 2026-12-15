#include "Game/UI/PauseMenu.h"

#include "Engine/Core/Input.h"
#include "Engine/Core/Time.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/SceneManager.h"
#include "Engine/Scene/Transform.h"
#include "Engine/UI/UIMenu.h"
#include "Engine/UI/UINavigation.h"
#include "Game/Audio/GameAudio.h"
#include "Game/Common/GameInput.h"
#include "Game/Scene/TitleScene.h"
#include "Game/UI/SettingsMenu.h"

PauseMenu* PauseMenu::Create(Scene& scene, Transform* parent)
{
	GameObject* owner = scene.CreateGameObject("Pause Menu");
	UIMenu* menu = owner->AddComponent<UIMenu>();
	menu->SetTitle("ポーズ");
	menu->SetAnchor(Vector2(0.5f, 0.5f));
	menu->SetSize(Vector2(PANEL_WIDTH, PANEL_HEIGHT));
	menu->SetSortingOrder(SORTING_ORDER);
	menu->SetBackdropColor(Color(0.0f, 0.0f, 0.0f, 0.5f));
	menu->SetHintText("↑↓：選択　Enter / A：決定　Esc / B：戻る");
	menu->SetSounds(GameAudio::CreateMenuSounds(owner));
	menu->SetEnabled(false);
	if (parent != nullptr)
	{
		owner->GetTransform()->SetParent(parent);
	}
	SettingsMenu* settingsMenu = SettingsMenu::Create(scene, parent);
	return owner->AddComponent<PauseMenu>(menu, settingsMenu);
}

PauseMenu::PauseMenu(UIMenu* menu, SettingsMenu* settingsMenu)
	: menu_(menu)
	, settingsMenu_(settingsMenu)
{
	const int page = menu_->AddPage("ポーズ");
	menu_->AddItem(page, UIMenu::MakeButton("ゲームに戻る", [this]() { Resume(); }));
	menu_->AddItem(page, UIMenu::MakeButton("設定", [this]() { OpenSettings(); }, "音量・画面・カメラ・キー割り当て"));
	menu_->AddItem(page, UIMenu::MakeButton("タイトルへ戻る", [this]() { ReturnToTitle(); }, "今のプレイの記録は残りません"));
	menu_->SetOnCancel([this]() { Resume(); });
}

const char* PauseMenu::GetTypeName() const
{
	return "PauseMenu";
}

void PauseMenu::Update()
{
	// シーンを切り替えている途中（ゴール後・タイトルへ戻る途中）は開け閉めしない
	if (SceneManager::IsTransitioning())
	{
		return;
	}
	if (!isPaused_)
	{
		if (UINavigation::IsMenu())
		{
			UINavigation::Consume();
			Pause();
		}
		return;
	}
	// ポーズ中に Start をもう一度押したら戻る（Esc はメニューの「戻る」として UIMenu が受け取る）
	if (!settingsMenu_->IsOpen() && UINavigation::IsMenu() && !UINavigation::IsCancel())
	{
		UINavigation::Consume();
		Resume();
	}
}

void PauseMenu::OnDestroy()
{
	// ポーズしたままシーンを抜けても、次のシーンが止まったままにならないように
	if (isPaused_)
	{
		RestoreGameState();
	}
}

void PauseMenu::Pause()
{
	if (isPaused_)
	{
		return;
	}
	isPaused_ = true;
	previousTimeScale_ = Time::GetTimeScale();
	previousLockState_ = Cursor::GetLockState();
	Time::SetTimeScale(0.0f);
	GameInput::SetEnabled(false);
	Cursor::SetLockState(CURSOR_LOCK_MODE::NONE);

	menu_->ResetSelection();
	menu_->SetInteractable(true);
	menu_->SetEnabled(true);
	menu_->PlayMenuSound(menu_->GetSounds().submit);
}

void PauseMenu::Resume()
{
	if (!isPaused_)
	{
		return;
	}
	settingsMenu_->Close();
	menu_->SetEnabled(false);
	RestoreGameState();
}

bool PauseMenu::IsPaused() const
{
	return isPaused_;
}

void PauseMenu::OpenSettings()
{
	menu_->SetEnabled(false);
	settingsMenu_->Open([this]() { menu_->SetEnabled(true); });
}

void PauseMenu::ReturnToTitle()
{
	// フェードの間に 2 回押されないよう、操作を止める（ポーズのまま切り替える。戻すのは OnDestroy）
	menu_->SetInteractable(false);
	SceneManager::LoadScene(TitleScene::NAME, FADE_DURATION);
}

void PauseMenu::RestoreGameState()
{
	isPaused_ = false;
	Time::SetTimeScale(previousTimeScale_);
	GameInput::SetEnabled(true);
	Cursor::SetLockState(previousLockState_);
	// 止めている間に動いたマウスの量で、視点が跳ねないように
	Input::ResetMouseDelta();
}
