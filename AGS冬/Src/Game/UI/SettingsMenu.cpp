#include "Game/UI/SettingsMenu.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <DxLib.h>
#include "Engine/Core/Input.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Transform.h"
#include "Engine/UI/UIMenu.h"
#include "Engine/UI/UINavigation.h"
#include "Game/Audio/GameAudio.h"
#include "Game/Common/GameInput.h"
#include "Game/Settings/SettingsManager.h"

namespace
{
	// 音量の段階の数（0〜10）
	constexpr int VOLUME_STEPS = 10;
	// 視野角を 1 回で変える量（度）
	constexpr float FIELD_OF_VIEW_STEP = 5.0f;
	// カメラ感度を 1 回で変える量
	constexpr float SENSITIVITY_STEP = 0.1f;

	/// <summary>
	/// 音量を「■■■□□ 6」のような表示にする
	/// </summary>
	/// <param name="volume">音量（0〜1）</param>
	/// <returns>表示</returns>
	std::string FormatVolume(float volume)
	{
		const int level = static_cast<int>(std::lround(volume * VOLUME_STEPS));
		std::string text;
		for (int i = 0; i < VOLUME_STEPS; ++i)
		{
			text += i < level ? "■" : "□";
		}
		return text + " " + std::to_string(level);
	}

	/// <summary>
	/// 音量を 1 段階変える
	/// </summary>
	/// <param name="volume">音量（0〜1）</param>
	/// <param name="delta">-1 か +1</param>
	/// <returns>変えた音量</returns>
	float StepVolume(float volume, int delta)
	{
		const int level = std::clamp(static_cast<int>(std::lround(volume * VOLUME_STEPS)) + delta, 0, VOLUME_STEPS);
		return static_cast<float>(level) / VOLUME_STEPS;
	}

	/// <summary>
	/// 一覧の中で 1 つ隣の値を選ぶ（端では止まる）
	/// </summary>
	/// <param name="values">一覧</param>
	/// <param name="current">今の値</param>
	/// <param name="delta">-1 か +1</param>
	/// <returns>隣の値（一覧に無ければ最初の値）</returns>
	template<class T>
	T StepInList(const std::vector<T>& values, const T& current, int delta)
	{
		const auto found = std::find(values.begin(), values.end(), current);
		if (found == values.end())
		{
			return values.front();
		}
		const int index = std::clamp(static_cast<int>(found - values.begin()) + delta, 0, static_cast<int>(values.size()) - 1);
		return values[index];
	}

	/// <summary>
	/// 小数を決まった桁で文字にする
	/// </summary>
	/// <param name="value">値</param>
	/// <param name="format">書式（printf と同じ）</param>
	/// <returns>文字</returns>
	std::string FormatFloat(float value, const char* format)
	{
		char buffer[32] = {};
		snprintf(buffer, sizeof(buffer), format, value);
		return buffer;
	}

	/// <summary>
	/// オン / オフの表示
	/// </summary>
	/// <param name="isOn">オンか</param>
	/// <returns>表示</returns>
	std::string FormatOnOff(bool isOn)
	{
		return isOn ? "オン" : "オフ";
	}
}

SettingsMenu* SettingsMenu::Create(Scene& scene, Transform* parent)
{
	GameObject* owner = scene.CreateGameObject("Settings Menu");
	UIMenu* menu = owner->AddComponent<UIMenu>();
	menu->SetTitle("設定");
	menu->SetAnchor(Vector2(0.5f, 0.5f));
	menu->SetSize(Vector2(PANEL_WIDTH, PANEL_HEIGHT));
	menu->SetSortingOrder(SORTING_ORDER);
	menu->SetBackdropColor(Color(0.0f, 0.0f, 0.0f, 0.55f));
	menu->SetSounds(GameAudio::CreateMenuSounds(owner));
	menu->SetEnabled(false);
	if (parent != nullptr)
	{
		owner->GetTransform()->SetParent(parent);
	}
	return owner->AddComponent<SettingsMenu>(menu);
}

SettingsMenu::SettingsMenu(UIMenu* menu)
	: menu_(menu)
{
	BuildItems();
}

const char* SettingsMenu::GetTypeName() const
{
	return "SettingsMenu";
}

void SettingsMenu::Update()
{
	if (isOpen_ && isRebinding_)
	{
		UpdateRebind();
	}
}

void SettingsMenu::Open(std::function<void()> onClosed)
{
	onClosed_ = std::move(onClosed);
	isOpen_ = true;
	pendingResolution_ = SettingsManager::Get().resolution;
	isPendingFullScreen_ = SettingsManager::Get().isFullScreen;
	menu_->ResetSelection();
	menu_->SetInteractable(true);
	menu_->SetEnabled(true);
}

void SettingsMenu::Close()
{
	if (!isOpen_)
	{
		return;
	}
	EndRebind();
	SettingsManager::Save();
	isOpen_ = false;
	menu_->SetEnabled(false);
	if (onClosed_)
	{
		// 閉じた後の処理の中で、もう一度開かれても困らないよう、先に取り出してから呼ぶ
		const std::function<void()> onClosed = std::move(onClosed_);
		onClosed_ = nullptr;
		onClosed();
	}
}

bool SettingsMenu::IsOpen() const
{
	return isOpen_;
}

void SettingsMenu::BuildItems()
{
	BuildSoundPage();
	BuildDisplayPage();
	BuildCameraPage();
	BuildBindingPage("キーボード", INPUT_DEVICE::KEYBOARD);
	BuildBindingPage("パッド", INPUT_DEVICE::GAMEPAD);
	menu_->SetOnCancel([this]() { Close(); });
}

void SettingsMenu::BuildSoundPage()
{
	const int page = menu_->AddPage("サウンド");
	menu_->AddItem(page, UIMenu::MakeSelector("全体の音量",
		[]() { return FormatVolume(SettingsManager::Get().masterVolume); },
		[this](int delta) { Edit([delta](GameSettings& s) { s.masterVolume = StepVolume(s.masterVolume, delta); }); },
		"すべての音の大きさ"));
	menu_->AddItem(page, UIMenu::MakeSelector("BGM",
		[]() { return FormatVolume(SettingsManager::Get().bgmVolume); },
		[this](int delta) { Edit([delta](GameSettings& s) { s.bgmVolume = StepVolume(s.bgmVolume, delta); }); },
		"音楽の大きさ"));
	menu_->AddItem(page, UIMenu::MakeSelector("効果音",
		[]() { return FormatVolume(SettingsManager::Get().seVolume); },
		[this](int delta) { Edit([delta](GameSettings& s) { s.seVolume = StepVolume(s.seVolume, delta); }); },
		"ジャンプやメニューの音の大きさ"));
	menu_->AddItem(page, UIMenu::MakeButton("戻る", [this]() { Close(); }, "設定を保存して閉じる"));
}

void SettingsMenu::BuildDisplayPage()
{
	const int page = menu_->AddPage("画面");
	menu_->AddItem(page, UIMenu::MakeSelector("画面モード",
		[this]() { return std::string(isPendingFullScreen_ ? "フルスクリーン" : "ウィンドウ"); },
		[this](int) { isPendingFullScreen_ = !isPendingFullScreen_; },
		"「適用」を選ぶと切り替わる"));
	menu_->AddItem(page, UIMenu::MakeSelector("解像度",
		[this]() { return std::to_string(pendingResolution_.width) + " × " + std::to_string(pendingResolution_.height); },
		[this](int delta) { pendingResolution_ = StepInList(Screen::GetResolutions(), pendingResolution_, delta); },
		"ゲームを描く大きさ。「適用」を選ぶと切り替わる"));
	UIMenu::Item apply = UIMenu::MakeButton("適用", [this]()
	{
		Edit([this](GameSettings& s)
		{
			s.resolution = pendingResolution_;
			s.isFullScreen = isPendingFullScreen_;
		});
	}, "選んだ画面モードと解像度に切り替える");
	apply.getValue = [this]() { return std::string(HasPendingDisplayChange() ? "未適用の変更あり" : "－"); };
	menu_->AddItem(page, apply);

	menu_->AddItem(page, UIMenu::MakeSelector("垂直同期",
		[]() { return FormatOnOff(SettingsManager::Get().isVSync); },
		[this](int) { Edit([](GameSettings& s) { s.isVSync = !s.isVSync; }); },
		"オンにすると画面のちらつき（ティアリング）が無くなるが、モニターのリフレッシュレートが上限になる"));
	menu_->AddItem(page, UIMenu::MakeSelector("フレームレート",
		[]() { return std::string(SettingsManager::Get().frameRateMode == FRAME_RATE_MODE::FIXED ? "固定" : "可変"); },
		[this](int) { Edit([](GameSettings& s) { s.frameRateMode = s.frameRateMode == FRAME_RATE_MODE::FIXED ? FRAME_RATE_MODE::VARIABLE : FRAME_RATE_MODE::FIXED; }); },
		"可変：上限なし（垂直同期がオンならモニターに合わせる）　固定：上限 FPS で止める"));
	menu_->AddItem(page, UIMenu::MakeSelector("上限 FPS",
		[]()
		{
			const GameSettings& settings = SettingsManager::Get();
			const std::string value = std::to_string(settings.frameRateLimit) + " FPS";
			return settings.frameRateMode == FRAME_RATE_MODE::FIXED ? value : value + "（固定のときだけ）";
		},
		[this](int delta)
		{
			Edit([delta](GameSettings& s)
			{
				const std::vector<int> limits(std::begin(GameSettings::FRAME_RATE_LIMITS), std::end(GameSettings::FRAME_RATE_LIMITS));
				s.frameRateLimit = StepInList(limits, s.frameRateLimit, delta);
			});
		},
		"フレームレートが「固定」のときの上限"));
	menu_->AddItem(page, UIMenu::MakeButton("戻る", [this]() { Close(); }, "設定を保存して閉じる"));
}

void SettingsMenu::BuildCameraPage()
{
	const int page = menu_->AddPage("カメラ");
	menu_->AddItem(page, UIMenu::MakeSelector("視野角",
		[]() { return FormatFloat(SettingsManager::Get().fieldOfView, "%.0f°"); },
		[this](int delta) { Edit([delta](GameSettings& s) { s.fieldOfView += FIELD_OF_VIEW_STEP * static_cast<float>(delta); }); },
		"広くすると周りが見やすくなるが、端がゆがんで見える"));
	menu_->AddItem(page, UIMenu::MakeSelector("カメラ感度",
		[]() { return FormatFloat(SettingsManager::Get().cameraSensitivity, "%.1f"); },
		[this](int delta) { Edit([delta](GameSettings& s) { s.cameraSensitivity += SENSITIVITY_STEP * static_cast<float>(delta); }); },
		"マウスと右スティックで視点を動かす速さ"));
	menu_->AddItem(page, UIMenu::MakeSelector("上下反転",
		[]() { return FormatOnOff(SettingsManager::Get().isInvertY); },
		[this](int) { Edit([](GameSettings& s) { s.isInvertY = !s.isInvertY; }); },
		"視点の上下の動きを逆にする"));
	menu_->AddItem(page, UIMenu::MakeButton("戻る", [this]() { Close(); }, "設定を保存して閉じる"));
}

void SettingsMenu::BuildBindingPage(const std::string& title, INPUT_DEVICE device)
{
	const int page = menu_->AddPage(title);
	const std::string waitingText = device == INPUT_DEVICE::GAMEPAD ? "ボタンを押してください" : "キーを押してください";
	const std::string cancelText = device == INPUT_DEVICE::GAMEPAD ? "Start / Back / Esc で取り消し" : "Esc で取り消し";
	for (const InputActionMap::Action& action : GameInput::GetActionMap().GetActions())
	{
		const std::string actionName = action.name;
		UIMenu::Item item = UIMenu::MakeButton(action.displayName, [this, actionName, device]() { BeginRebind(actionName, device); },
			"決定してから、割り当てたい" + std::string(device == INPUT_DEVICE::GAMEPAD ? "ボタン" : "キー") + "を押す（" + cancelText + "）");
		item.getValue = [this, actionName, device, waitingText]()
		{
			if (isRebinding_ && rebindAction_ == actionName && rebindDevice_ == device)
			{
				return waitingText;
			}
			return InputBinding::GetDisplayName(device, GameInput::GetActionMap().GetBinding(actionName, device));
		};
		menu_->AddItem(page, item);
	}
	menu_->AddItem(page, UIMenu::MakeButton("初期設定に戻す", []() { GameInput::GetActionMap().ResetToDefault(); },
		"キーボードとパッドの割り当てを最初の状態に戻す"));
	menu_->AddItem(page, UIMenu::MakeButton("戻る", [this]() { Close(); }, "設定を保存して閉じる"));
}

void SettingsMenu::Edit(const std::function<void(GameSettings&)>& edit)
{
	GameSettings settings = SettingsManager::Get();
	edit(settings);
	SettingsManager::Apply(settings);
}

void SettingsMenu::BeginRebind(const std::string& actionName, INPUT_DEVICE device)
{
	isRebinding_ = true;
	// 決定に使ったキーをそのまま割り当てないよう、次のフレームから受け付ける
	isRebindArmed_ = false;
	rebindAction_ = actionName;
	rebindDevice_ = device;
	menu_->SetInteractable(false);
}

void SettingsMenu::EndRebind()
{
	if (!isRebinding_)
	{
		return;
	}
	isRebinding_ = false;
	menu_->SetInteractable(true);
	// 割り当てに使ったキーで、メニューが動かないようにする
	UINavigation::Consume();
}

void SettingsMenu::UpdateRebind()
{
	if (!isRebindArmed_)
	{
		isRebindArmed_ = true;
		return;
	}

	// Esc（パッドなら Start・Back も）で取り消す。これらはメニューを開く・閉じるのに使うので割り当てられない
	const bool isCancelPressed = Input::GetKeyDown(KEY_INPUT_ESCAPE) || Input::GetMouseButtonDown(1)
		|| (rebindDevice_ == INPUT_DEVICE::GAMEPAD && (Input::GetPadButtonDown(XINPUT_BUTTON_START) || Input::GetPadButtonDown(XINPUT_BUTTON_BACK)));
	if (isCancelPressed)
	{
		menu_->PlayMenuSound(menu_->GetSounds().cancel);
		EndRebind();
		return;
	}

	int code = UNBOUND_INPUT;
	const bool isPressed = rebindDevice_ == INPUT_DEVICE::GAMEPAD ? Input::TryGetPressedPadButton(code) : Input::TryGetPressedKey(code);
	if (isPressed)
	{
		GameInput::GetActionMap().SetBinding(rebindAction_, rebindDevice_, code);
		menu_->PlayMenuSound(menu_->GetSounds().submit);
		EndRebind();
	}
}

bool SettingsMenu::HasPendingDisplayChange() const
{
	const GameSettings& settings = SettingsManager::Get();
	return !(pendingResolution_ == settings.resolution) || isPendingFullScreen_ != settings.isFullScreen;
}
