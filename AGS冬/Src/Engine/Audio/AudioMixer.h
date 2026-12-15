#pragma once

// 音のグループ（グループごとに音量を変えられる）
enum class AUDIO_GROUP
{
	BGM,	// 音楽
	SE,		// 効果音
	COUNT,	// 種類の数
};

// 音量の管理（Unity の AudioMixer のグループ音量に当たる、ごく簡単なもの）
// 実際に鳴る音量 = マスター音量 × グループの音量 × 音源ごとの音量。
// 音量を変えると版番号が増え、AudioSource はそれを見て鳴っている音の音量を付け直す
// （AudioMixer は鳴っている音を知らなくてよく、登録・解除の手間も要らない）。
class AudioMixer
{
public:
	/// <summary>
	/// 全体の音量を設定する
	/// </summary>
	/// <param name="volume">音量（0〜1）</param>
	static void SetMasterVolume(float volume);

	/// <summary>
	/// 全体の音量
	/// </summary>
	/// <returns>音量（0〜1）</returns>
	static float GetMasterVolume();

	/// <summary>
	/// グループの音量を設定する
	/// </summary>
	/// <param name="group">グループ</param>
	/// <param name="volume">音量（0〜1）</param>
	static void SetVolume(AUDIO_GROUP group, float volume);

	/// <summary>
	/// グループの音量
	/// </summary>
	/// <param name="group">グループ</param>
	/// <returns>音量（0〜1）</returns>
	static float GetVolume(AUDIO_GROUP group);

	/// <summary>
	/// 全体の音量を掛けた、グループの実際の音量
	/// </summary>
	/// <param name="group">グループ</param>
	/// <returns>音量（0〜1）</returns>
	static float GetEffectiveVolume(AUDIO_GROUP group);

	/// <summary>
	/// 音量の版番号（音量が変わるたびに増える）
	/// </summary>
	/// <returns>版番号</returns>
	static int GetVersion();

	/// <summary>
	/// 0〜1 の音量を DxLib の音量（0〜255）に直す
	/// </summary>
	/// <param name="volume">音量（0〜1）</param>
	/// <returns>DxLib の音量</returns>
	static int ToDxVolume(float volume);

private:
	static float masterVolume_;
	static float volumes_[static_cast<int>(AUDIO_GROUP::COUNT)];
	static int version_;
};
