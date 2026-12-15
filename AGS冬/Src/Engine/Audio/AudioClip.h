#pragma once

#include <string>

// 音のデータ 1 つ（Unity の AudioClip 相当）。Resources::LoadAudioClip で読み込み、同じファイルは使い回す。
// DxLib のサウンドハンドルを持つ。同じ音を重ねて鳴らせるよう、再生用のバッファを複数作っておく。
class AudioClip
{
public:
	// 同時に重ねて鳴らせる数（効果音を連打したとき用）
	static constexpr int BUFFER_COUNT = 4;

	AudioClip() = default;
	~AudioClip();

	AudioClip(const AudioClip&) = delete;
	AudioClip& operator=(const AudioClip&) = delete;

	/// <summary>
	/// ファイルから読み込む
	/// </summary>
	/// <param name="path">ファイルのパス（UTF-8）</param>
	/// <returns>読み込めたか</returns>
	bool Load(const std::string& path);

	/// <summary>
	/// DxLib のサウンドハンドル
	/// </summary>
	/// <returns>ハンドル（読み込んでいなければ -1）</returns>
	int GetHandle() const;

	/// <summary>
	/// 読み込んだファイルのパス
	/// </summary>
	/// <returns>パス</returns>
	const std::string& GetPath() const;

private:
	int handle_ = -1;
	std::string path_;
};
