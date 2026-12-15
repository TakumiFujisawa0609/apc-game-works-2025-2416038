#pragma once

#include "Engine/Audio/AudioMixer.h"
#include "Engine/Scene/Component.h"

class AudioClip;

// 音を鳴らすコンポーネント（Unity の AudioSource 相当）
// どのグループ（BGM / SE）の音かを持ち、音量はグループの音量に従う。
// timeScale の影響は受けない（ポーズ中も BGM は流れ、メニューの効果音も鳴る）。
class AudioSource : public Component
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="clip">鳴らす音（無ければ nullptr）</param>
	/// <param name="group">グループ</param>
	AudioSource(AudioClip* clip = nullptr, AUDIO_GROUP group = AUDIO_GROUP::SE);

	const char* GetTypeName() const override;
	void Start() override;
	void Update() override;
	void OnDisable() override;
	void OnInspectorGUI() override;

	/// <summary>
	/// 設定した音を鳴らす（鳴っていれば最初から）
	/// </summary>
	void Play();

	/// <summary>
	/// 止める
	/// </summary>
	void Stop();

	/// <summary>
	/// 鳴っているか
	/// </summary>
	/// <returns>鳴っていれば true</returns>
	bool IsPlaying() const;

	/// <summary>
	/// 別の音を 1 回だけ鳴らす（設定した音は止めない。効果音用）
	/// </summary>
	/// <param name="clip">鳴らす音</param>
	void PlayOneShot(AudioClip* clip);

	/// <summary>
	/// 鳴らす音を設定する
	/// </summary>
	/// <param name="clip">音</param>
	void SetClip(AudioClip* clip);

	/// <summary>
	/// くり返すか設定する
	/// </summary>
	/// <param name="isLoop">くり返すなら true</param>
	void SetLoop(bool isLoop);

	/// <summary>
	/// Start のときに自動で鳴らすか設定する
	/// </summary>
	/// <param name="isPlayOnStart">鳴らすなら true</param>
	void SetPlayOnStart(bool isPlayOnStart);

	/// <summary>
	/// この音源の音量を設定する（グループの音量に掛ける）
	/// </summary>
	/// <param name="volume">音量（0〜1）</param>
	void SetVolume(float volume);

private:
	/// <summary>
	/// サウンドハンドルに今の音量を付ける
	/// </summary>
	/// <param name="handle">サウンドハンドル</param>
	void ApplyVolume(int handle);

	AudioClip* clip_ = nullptr;
	AUDIO_GROUP group_ = AUDIO_GROUP::SE;
	float volume_ = 1.0f;
	bool isLoop_ = false;
	bool isPlayOnStart_ = false;
	int appliedMixerVersion_ = -1;
};
