#include "Engine/Core/Time.h"

#include <DxLib.h>
#include <Windows.h>

float Time::deltaTime_ = 0.0f;
float Time::unscaledDeltaTime_ = 0.0f;
float Time::fixedDeltaTime_ = 1.0f / 60.0f;
float Time::timeScale_ = 1.0f;
float Time::time_ = 0.0f;
float Time::unscaledTime_ = 0.0f;
int Time::frameCount_ = 0;
long long Time::previousCount_ = 0;
int Time::targetFrameRate_ = 0;

namespace
{
	// 残りがこれより長いときだけ Sleep する（Sleep は 1 ミリ秒単位で、少し長く眠ることがあるため。残りは回して待つ）
	constexpr long long SLEEP_MARGIN_MICROSECONDS = 2000;
}

float Time::GetDeltaTime()
{
	return deltaTime_;
}

float Time::GetUnscaledDeltaTime()
{
	return unscaledDeltaTime_;
}

float Time::GetFixedDeltaTime()
{
	return fixedDeltaTime_;
}

void Time::SetFixedDeltaTime(float fixedDeltaTime)
{
	if (fixedDeltaTime > 0.0f)
	{
		fixedDeltaTime_ = fixedDeltaTime;
	}
}

float Time::GetTimeScale()
{
	return timeScale_;
}

void Time::SetTimeScale(float timeScale)
{
	timeScale_ = timeScale < 0.0f ? 0.0f : timeScale;
}

float Time::GetTime()
{
	return time_;
}

float Time::GetUnscaledTime()
{
	return unscaledTime_;
}

int Time::GetFrameCount()
{
	return frameCount_;
}

void Time::Update()
{
	const long long now = GetNowHiPerformanceCount();
	if (previousCount_ == 0)
	{
		previousCount_ = now;
	}

	float elapsed = static_cast<float>(now - previousCount_) / 1000000.0f;
	previousCount_ = now;
	if (elapsed > MAX_DELTA_TIME)
	{
		elapsed = MAX_DELTA_TIME;
	}

	unscaledDeltaTime_ = elapsed;
	deltaTime_ = elapsed * timeScale_;
	unscaledTime_ += unscaledDeltaTime_;
	time_ += deltaTime_;
	++frameCount_;
}

void Time::OverrideDeltaTime(float unscaledDeltaTime)
{
	// このフレームの Update で足した分を差し戻してから付け直す
	unscaledTime_ += unscaledDeltaTime - unscaledDeltaTime_;
	time_ += unscaledDeltaTime * timeScale_ - deltaTime_;

	unscaledDeltaTime_ = unscaledDeltaTime;
	deltaTime_ = unscaledDeltaTime * timeScale_;
}

void Time::SetTargetFrameRate(int frameRate)
{
	targetFrameRate_ = frameRate > 0 ? frameRate : 0;
}

int Time::GetTargetFrameRate()
{
	return targetFrameRate_;
}

void Time::WaitForTargetFrameRate()
{
	if (targetFrameRate_ <= 0 || previousCount_ == 0)
	{
		return;
	}
	// このフレームが始まった時刻（Update で記録）から、1 フレームの時間が経つまで待つ
	const long long frameMicroseconds = 1000000LL / targetFrameRate_;
	const long long endCount = previousCount_ + frameMicroseconds;
	for (;;)
	{
		const long long remaining = endCount - GetNowHiPerformanceCount();
		if (remaining <= 0)
		{
			return;
		}
		if (remaining > SLEEP_MARGIN_MICROSECONDS)
		{
			Sleep(static_cast<DWORD>((remaining - SLEEP_MARGIN_MICROSECONDS) / 1000));
		}
		else
		{
			YieldProcessor();
		}
	}
}
