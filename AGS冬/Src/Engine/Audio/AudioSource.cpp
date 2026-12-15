#include "Engine/Audio/AudioSource.h"

#include <DxLib.h>
#include "Engine/Audio/AudioClip.h"
#include "Engine/Math/Mathf.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

AudioSource::AudioSource(AudioClip* clip, AUDIO_GROUP group)
	: clip_(clip)
	, group_(group)
{
}

const char* AudioSource::GetTypeName() const
{
	return "AudioSource";
}

void AudioSource::Start()
{
	if (isPlayOnStart_)
	{
		Play();
	}
}

void AudioSource::Update()
{
	// 音量の設定が変わっていたら、鳴っている音に付け直す
	if (appliedMixerVersion_ != AudioMixer::GetVersion() && clip_ != nullptr)
	{
		ApplyVolume(clip_->GetHandle());
	}
}

void AudioSource::OnDisable()
{
	Stop();
}

void AudioSource::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::Text("音: %s", clip_ != nullptr ? clip_->GetPath().c_str() : "なし");
	ImGui::Text("グループ: %s", group_ == AUDIO_GROUP::BGM ? "BGM" : "SE");
	ImGui::Text("再生中: %s", IsPlaying() ? "はい" : "いいえ");
	if (ImGui::SliderFloat("音量", &volume_, 0.0f, 1.0f))
	{
		appliedMixerVersion_ = -1;
	}
	if (ImGui::Button("再生"))
	{
		Play();
	}
	ImGui::SameLine();
	if (ImGui::Button("停止"))
	{
		Stop();
	}
#endif
}

void AudioSource::Play()
{
	if (clip_ == nullptr || clip_->GetHandle() == -1)
	{
		return;
	}
	ApplyVolume(clip_->GetHandle());
	PlaySoundMem(clip_->GetHandle(), isLoop_ ? DX_PLAYTYPE_LOOP : DX_PLAYTYPE_BACK, TRUE);
}

void AudioSource::Stop()
{
	if (clip_ != nullptr && clip_->GetHandle() != -1)
	{
		StopSoundMem(clip_->GetHandle());
	}
}

bool AudioSource::IsPlaying() const
{
	return clip_ != nullptr && clip_->GetHandle() != -1 && CheckSoundMem(clip_->GetHandle()) == 1;
}

void AudioSource::PlayOneShot(AudioClip* clip)
{
	if (clip == nullptr || clip->GetHandle() == -1)
	{
		return;
	}
	ApplyVolume(clip->GetHandle());
	PlaySoundMem(clip->GetHandle(), DX_PLAYTYPE_BACK, TRUE);
}

void AudioSource::SetClip(AudioClip* clip)
{
	if (clip_ != clip)
	{
		Stop();
	}
	clip_ = clip;
	appliedMixerVersion_ = -1;
}

void AudioSource::SetLoop(bool isLoop)
{
	isLoop_ = isLoop;
}

void AudioSource::SetPlayOnStart(bool isPlayOnStart)
{
	isPlayOnStart_ = isPlayOnStart;
}

void AudioSource::SetVolume(float volume)
{
	volume_ = Mathf::Clamp01(volume);
	appliedMixerVersion_ = -1;
}

void AudioSource::ApplyVolume(int handle)
{
	if (handle == -1)
	{
		return;
	}
	// 音量はサウンドハンドルに付く（同じ音を別の音源から違う音量で同時に鳴らすことはできない。要確認：必要になったら DuplicateSoundMem で分ける）
	ChangeVolumeSoundMem(AudioMixer::ToDxVolume(AudioMixer::GetEffectiveVolume(group_) * volume_), handle);
	appliedMixerVersion_ = AudioMixer::GetVersion();
}
