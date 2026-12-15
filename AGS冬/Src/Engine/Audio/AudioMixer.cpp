#include "Engine/Audio/AudioMixer.h"

#include <cmath>
#include "Engine/Math/Mathf.h"

float AudioMixer::masterVolume_ = 1.0f;
float AudioMixer::volumes_[static_cast<int>(AUDIO_GROUP::COUNT)] = { 1.0f, 1.0f };
int AudioMixer::version_ = 0;

void AudioMixer::SetMasterVolume(float volume)
{
	masterVolume_ = Mathf::Clamp01(volume);
	++version_;
}

float AudioMixer::GetMasterVolume()
{
	return masterVolume_;
}

void AudioMixer::SetVolume(AUDIO_GROUP group, float volume)
{
	volumes_[static_cast<int>(group)] = Mathf::Clamp01(volume);
	++version_;
}

float AudioMixer::GetVolume(AUDIO_GROUP group)
{
	return volumes_[static_cast<int>(group)];
}

float AudioMixer::GetEffectiveVolume(AUDIO_GROUP group)
{
	return masterVolume_ * GetVolume(group);
}

int AudioMixer::GetVersion()
{
	return version_;
}

int AudioMixer::ToDxVolume(float volume)
{
	// 人の耳は音の大きさを対数で感じるので、0〜1 をそのまま 0〜255 にすると小さい側がすぐ聞こえなくなる。
	// 2 乗して、つまみの真ん中あたりで「半分くらいの大きさ」に聞こえるようにする（簡易的なカーブ）
	const float curved = Mathf::Clamp01(volume) * Mathf::Clamp01(volume);
	return static_cast<int>(std::lround(curved * 255.0f));
}
