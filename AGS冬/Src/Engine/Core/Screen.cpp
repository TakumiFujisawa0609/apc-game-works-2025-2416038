#include "Engine/Core/Screen.h"

#include <DxLib.h>

namespace
{
	// 選べる解像度の候補（16:9）
	const Resolution CANDIDATES[] =
	{
		{ 1280, 720 },
		{ 1366, 768 },
		{ 1600, 900 },
		{ 1920, 1080 },
		{ 2560, 1440 },
		{ 3840, 2160 },
	};
}

Screen::State Screen::current_;
Screen::State Screen::pending_;
bool Screen::hasPendingChange_ = false;

bool Resolution::operator==(const Resolution& other) const
{
	return width == other.width && height == other.height;
}

int Screen::GetWidth()
{
	return current_.resolution.width;
}

int Screen::GetHeight()
{
	return current_.resolution.height;
}

bool Screen::IsFullScreen()
{
	return current_.isFullScreen;
}

bool Screen::IsVSync()
{
	return current_.isVSync;
}

void Screen::SetResolution(const Resolution& resolution, bool isFullScreen)
{
	if (!hasPendingChange_)
	{
		pending_ = current_;
	}
	pending_.resolution = resolution;
	pending_.isFullScreen = isFullScreen;
	hasPendingChange_ = true;
}

void Screen::SetVSync(bool isVSync)
{
	if (!hasPendingChange_)
	{
		pending_ = current_;
	}
	pending_.isVSync = isVSync;
	hasPendingChange_ = true;
}

std::vector<Resolution> Screen::GetResolutions()
{
	const Resolution desktop = GetDesktopResolution();
	std::vector<Resolution> result;
	for (const Resolution& candidate : CANDIDATES)
	{
		if (candidate.width <= desktop.width && candidate.height <= desktop.height)
		{
			result.push_back(candidate);
		}
	}
	if (result.empty())
	{
		result.push_back(CANDIDATES[0]);
	}
	return result;
}

Resolution Screen::GetDesktopResolution()
{
	// DxLib を初期化する前でも使える（モニターの今の設定を返す）
	int width = 0;
	int height = 0;
	int colorBitDepth = 0;
	if (GetDefaultState(&width, &height, &colorBitDepth) != 0 || width <= 0 || height <= 0)
	{
		return CANDIDATES[0];
	}
	return { width, height };
}

void Screen::Setup(const Resolution& resolution, bool isFullScreen, bool isVSync)
{
	current_.resolution = resolution;
	current_.isFullScreen = isFullScreen;
	current_.isVSync = isVSync;
	hasPendingChange_ = false;
}

bool Screen::HasPendingChange()
{
	return hasPendingChange_;
}

Screen::State Screen::TakePendingChange(State& outPrevious)
{
	outPrevious = current_;
	current_ = pending_;
	hasPendingChange_ = false;
	return current_;
}
