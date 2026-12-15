#include "Engine/Scene/SceneManager.h"

#include <DxLib.h>
#include "Engine/Core/Resources.h"
#include "Engine/Debug/Debug.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Scene/SavedTransforms.h"
#include "Engine/Scene/Scene.h"

std::map<std::string, SceneManager::SceneFactory> SceneManager::factories_;
std::unique_ptr<Scene> SceneManager::activeScene_;
std::string SceneManager::pendingSceneName_;
bool SceneManager::hasPendingLoad_ = false;
SceneManager::TRANSITION_STATE SceneManager::transitionState_ = SceneManager::TRANSITION_STATE::NONE;
std::string SceneManager::transitionSceneName_;
float SceneManager::fadeDuration_ = 0.0f;
float SceneManager::fadeAlpha_ = 0.0f;
Color SceneManager::fadeColor_ = Color(0.0f, 0.0f, 0.0f, 1.0f);
std::unique_ptr<Scene> SceneManager::loadingScene_;
float SceneManager::loadingTime_ = 0.0f;
bool SceneManager::isReadyToActivate_ = false;
SceneManager::LoadingScreenDrawer SceneManager::loadingScreen_;

void SceneManager::RegisterScene(const std::string& name, SceneFactory factory)
{
	factories_[name] = std::move(factory);
}

void SceneManager::LoadScene(const std::string& name)
{
	if (factories_.find(name) == factories_.end())
	{
		Debug::LogError("登録されていないシーンです: " + name);
		return;
	}
	// 読み込みの途中で別のシーンに変えると、読み込み中のシーンが宙に浮くので受け付けない
	if (IsLoading())
	{
		return;
	}
	// すぐに切り替えるときは、途中のフェードをやめる（読み込みの間はフェードの色の画面で待つ）
	transitionState_ = TRANSITION_STATE::NONE;
	fadeDuration_ = 0.0f;
	fadeColor_ = Color::BLACK;
	pendingSceneName_ = name;
	hasPendingLoad_ = true;
}

void SceneManager::LoadScene(const std::string& name, float fadeDuration, const Color& fadeColor)
{
	if (transitionState_ != TRANSITION_STATE::NONE || hasPendingLoad_)
	{
		return;
	}
	if (factories_.find(name) == factories_.end())
	{
		Debug::LogError("登録されていないシーンです: " + name);
		return;
	}
	if (fadeDuration <= 0.0f)
	{
		LoadScene(name);
		return;
	}
	transitionState_ = TRANSITION_STATE::FADE_OUT;
	transitionSceneName_ = name;
	fadeDuration_ = fadeDuration;
	fadeColor_ = fadeColor;
	fadeAlpha_ = 0.0f;
}

bool SceneManager::IsTransitioning()
{
	return transitionState_ != TRANSITION_STATE::NONE || hasPendingLoad_;
}

bool SceneManager::IsLoading()
{
	return transitionState_ == TRANSITION_STATE::LOADING;
}

void SceneManager::SetLoadingScreen(LoadingScreenDrawer drawer)
{
	loadingScreen_ = std::move(drawer);
}

void SceneManager::UpdateTransition(float deltaTime)
{
	switch (transitionState_)
	{
	case TRANSITION_STATE::FADE_OUT:
		fadeAlpha_ += deltaTime / fadeDuration_;
		if (fadeAlpha_ >= 1.0f)
		{
			// 真っ暗になったら切り替えを予約する（実際に前のシーンを消すのはこのフレームの最後）
			fadeAlpha_ = 1.0f;
			pendingSceneName_ = transitionSceneName_;
			hasPendingLoad_ = true;
			transitionState_ = TRANSITION_STATE::LOADING;
		}
		break;

	case TRANSITION_STATE::LOADING:
	{
		// 前のシーンを消すのを待っている間は何もしない
		if (loadingScene_ == nullptr)
		{
			break;
		}
		Resources::UpdatePreload();
		loadingTime_ += deltaTime;
		const bool isScreenShown = loadingTime_ >= LOADING_SCREEN_DELAY;
		const bool isScreenLongEnough = loadingTime_ >= LOADING_SCREEN_DELAY + LOADING_SCREEN_MIN_TIME;
		if (!Resources::IsPreloading() && (!isScreenShown || isScreenLongEnough))
		{
			isReadyToActivate_ = true;
		}
		break;
	}

	case TRANSITION_STATE::FADE_IN:
		fadeAlpha_ -= deltaTime / fadeDuration_;
		if (fadeAlpha_ <= 0.0f)
		{
			fadeAlpha_ = 0.0f;
			transitionState_ = TRANSITION_STATE::NONE;
		}
		break;

	case TRANSITION_STATE::NONE:
		break;
	}
}

void SceneManager::RenderTransition()
{
	if (fadeAlpha_ <= 0.0f)
	{
		return;
	}
	int width = 0;
	int height = 0;
	GetDrawScreenSize(&width, &height);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(Mathf::Clamp01(fadeAlpha_) * 255.0f));
	DrawBox(0, 0, width, height, fadeColor_.WithAlpha(1.0f).ToDxColor(), TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	if (IsLoading() && loadingScene_ != nullptr && loadingScreen_ && loadingTime_ >= LOADING_SCREEN_DELAY)
	{
		loadingScreen_(Resources::GetPreloadProgress(), loadingTime_ - LOADING_SCREEN_DELAY);
	}
}

void SceneManager::ReloadActiveScene()
{
	if (activeScene_ != nullptr)
	{
		LoadScene(activeScene_->GetName());
	}
}

Scene* SceneManager::GetActiveScene()
{
	return activeScene_.get();
}

std::vector<std::string> SceneManager::GetSceneNames()
{
	std::vector<std::string> names;
	for (const auto& pair : factories_)
	{
		names.push_back(pair.first);
	}
	return names;
}

void SceneManager::ProcessPendingLoad()
{
	if (hasPendingLoad_)
	{
		BeginLoad();
	}
	else if (isReadyToActivate_)
	{
		ActivateLoadedScene();
	}
}

void SceneManager::BeginLoad()
{
	hasPendingLoad_ = false;
	UnloadActiveScene();

	// 読み込みの間はフェードの色の画面にしておく（すぐに切り替えるときも、前のシーンの最後の絵を残さない）
	transitionState_ = TRANSITION_STATE::LOADING;
	fadeAlpha_ = 1.0f;
	loadingTime_ = 0.0f;
	isReadyToActivate_ = false;
	loadingScene_ = factories_[pendingSceneName_]();
	loadingScene_->OnPreload();
	Debug::Log("シーンの読み込みを始めました: " + pendingSceneName_);
}

void SceneManager::ActivateLoadedScene()
{
	isReadyToActivate_ = false;
	activeScene_ = std::move(loadingScene_);
	activeScene_->OnLoad();
	// インスペクタで保存した Transform があれば、コードで組み立てた値を上書きする（Start より前）
	SavedTransforms::Apply(*activeScene_);
	Debug::Log("シーンを読み込みました: " + activeScene_->GetName() + "（" + std::to_string(loadingTime_) + " 秒）");

	if (fadeDuration_ > 0.0f)
	{
		transitionState_ = TRANSITION_STATE::FADE_IN;
	}
	else
	{
		transitionState_ = TRANSITION_STATE::NONE;
		fadeAlpha_ = 0.0f;
	}
}

void SceneManager::UnloadActiveScene()
{
	if (activeScene_ != nullptr)
	{
		activeScene_->DestroyAll();
		activeScene_.reset();
	}
	loadingScene_.reset();
}
