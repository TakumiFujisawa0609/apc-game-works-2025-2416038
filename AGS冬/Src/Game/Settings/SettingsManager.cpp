#include "Game/Settings/SettingsManager.h"

#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include "Engine/Audio/AudioMixer.h"
#include "Engine/Core/Application.h"
#include "Engine/Core/Screen.h"
#include "Engine/Core/Time.h"
#include "Engine/Debug/Debug.h"
#include "Game/Common/GameInput.h"

namespace
{
	// 保存するフォルダ
	constexpr const char* SAVE_DIRECTORY = "Saved";
	// ファイルの中の、キーの割り当てを入れるキー
	constexpr const char* INPUT_KEY = "input";
	// ファイルの中の、設定を入れるキー
	constexpr const char* SETTINGS_KEY = "settings";
}

GameSettings SettingsManager::settings_;

void SettingsManager::Load()
{
	std::ifstream file(FILE_PATH);
	if (file)
	{
		const nlohmann::json json = nlohmann::json::parse(file, nullptr, false);
		if (json.is_object())
		{
			const auto settings = json.find(SETTINGS_KEY);
			if (settings != json.end())
			{
				settings_.FromJson(*settings);
			}
			const auto input = json.find(INPUT_KEY);
			if (input != json.end())
			{
				GameInput::GetActionMap().FromJson(*input);
			}
		}
		else
		{
			Debug::LogWarning(std::string("設定ファイルが壊れているので初期値を使います: ") + FILE_PATH);
		}
	}
	settings_.Validate();
}

bool SettingsManager::Save()
{
	nlohmann::json json;
	settings_.ToJson(json[SETTINGS_KEY]);
	GameInput::GetActionMap().ToJson(json[INPUT_KEY]);

	std::error_code error;
	std::filesystem::create_directories(SAVE_DIRECTORY, error);
	std::ofstream file(FILE_PATH);
	if (!file)
	{
		Debug::LogError(std::string("設定を保存できませんでした: ") + FILE_PATH);
		return false;
	}
	file << json.dump(4);
	return true;
}

const GameSettings& SettingsManager::Get()
{
	return settings_;
}

void SettingsManager::Apply(const GameSettings& settings)
{
	GameSettings next = settings;
	next.Validate();

	// 画面は作り直しが重いので、変わったものだけ予約する（反映はフレームの切れ目）
	if (!(next.resolution == settings_.resolution) || next.isFullScreen != settings_.isFullScreen)
	{
		Screen::SetResolution(next.resolution, next.isFullScreen);
	}
	if (next.isVSync != settings_.isVSync)
	{
		Screen::SetVSync(next.isVSync);
	}
	Time::SetTargetFrameRate(next.GetTargetFrameRate());

	settings_ = next;
	ApplyAudio();
}

void SettingsManager::FillApplicationSettings(ApplicationSettings& outSettings)
{
	outSettings.resolution = settings_.resolution;
	outSettings.isFullScreen = settings_.isFullScreen;
	outSettings.isVSync = settings_.isVSync;
	outSettings.targetFrameRate = settings_.GetTargetFrameRate();
}

void SettingsManager::ApplyAfterStartup()
{
	ApplyAudio();
}

void SettingsManager::ApplyAudio()
{
	AudioMixer::SetMasterVolume(settings_.masterVolume);
	AudioMixer::SetVolume(AUDIO_GROUP::BGM, settings_.bgmVolume);
	AudioMixer::SetVolume(AUDIO_GROUP::SE, settings_.seVolume);
}
