#include "Game/Settings/GameSettings.h"

#include <algorithm>
#include <nlohmann/json.hpp>
#include "Engine/Math/Mathf.h"

namespace
{
	/// <summary>
	/// JSON に値があれば読む
	/// </summary>
	/// <param name="json">読む元</param>
	/// <param name="key">キー</param>
	/// <param name="value">読んだ値を入れる先（無ければそのまま）</param>
	template<class T>
	void ReadValue(const nlohmann::json& json, const char* key, T& value)
	{
		const auto found = json.find(key);
		if (found == json.end())
		{
			return;
		}
		try
		{
			value = found->get<T>();
		}
		catch (const nlohmann::json::exception&)
		{
			// 型が違えば読まない
		}
	}
}

int GameSettings::GetTargetFrameRate() const
{
	return frameRateMode == FRAME_RATE_MODE::FIXED ? frameRateLimit : 0;
}

void GameSettings::Validate()
{
	masterVolume = Mathf::Clamp01(masterVolume);
	bgmVolume = Mathf::Clamp01(bgmVolume);
	seVolume = Mathf::Clamp01(seVolume);
	fieldOfView = Mathf::Clamp(fieldOfView, MIN_FIELD_OF_VIEW, MAX_FIELD_OF_VIEW);
	cameraSensitivity = Mathf::Clamp(cameraSensitivity, MIN_CAMERA_SENSITIVITY, MAX_CAMERA_SENSITIVITY);

	// 選べる値の中に無ければ近いものにする
	const int* limitsBegin = std::begin(FRAME_RATE_LIMITS);
	const int* limitsEnd = std::end(FRAME_RATE_LIMITS);
	if (std::find(limitsBegin, limitsEnd, frameRateLimit) == limitsEnd)
	{
		frameRateLimit = 60;
	}
	const std::vector<Resolution> resolutions = Screen::GetResolutions();
	if (std::find(resolutions.begin(), resolutions.end(), resolution) == resolutions.end())
	{
		resolution = resolutions.front();
	}
}

void GameSettings::ToJson(nlohmann::json& json) const
{
	json["masterVolume"] = masterVolume;
	json["bgmVolume"] = bgmVolume;
	json["seVolume"] = seVolume;
	json["isFullScreen"] = isFullScreen;
	json["resolution"] = { { "width", resolution.width }, { "height", resolution.height } };
	json["isVSync"] = isVSync;
	json["frameRateMode"] = frameRateMode == FRAME_RATE_MODE::FIXED ? "fixed" : "variable";
	json["frameRateLimit"] = frameRateLimit;
	json["fieldOfView"] = fieldOfView;
	json["cameraSensitivity"] = cameraSensitivity;
	json["isInvertY"] = isInvertY;
}

void GameSettings::FromJson(const nlohmann::json& json)
{
	if (!json.is_object())
	{
		return;
	}
	ReadValue(json, "masterVolume", masterVolume);
	ReadValue(json, "bgmVolume", bgmVolume);
	ReadValue(json, "seVolume", seVolume);
	ReadValue(json, "isFullScreen", isFullScreen);
	const auto resolutionJson = json.find("resolution");
	if (resolutionJson != json.end() && resolutionJson->is_object())
	{
		ReadValue(*resolutionJson, "width", resolution.width);
		ReadValue(*resolutionJson, "height", resolution.height);
	}
	ReadValue(json, "isVSync", isVSync);
	std::string mode;
	ReadValue(json, "frameRateMode", mode);
	if (!mode.empty())
	{
		frameRateMode = mode == "fixed" ? FRAME_RATE_MODE::FIXED : FRAME_RATE_MODE::VARIABLE;
	}
	ReadValue(json, "frameRateLimit", frameRateLimit);
	ReadValue(json, "fieldOfView", fieldOfView);
	ReadValue(json, "cameraSensitivity", cameraSensitivity);
	ReadValue(json, "isInvertY", isInvertY);
}
