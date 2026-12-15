#pragma once

#include <string>

// アニメーションだけが入ったファイル（Unity の AnimationClip 相当）
// Mixamo などから書き出した「骨の動きだけのモデル」（.mv1 / .fbx など）を読み込んで持つ。
// モデル本体とは別のファイルにしておくと、同じ骨組みのキャラで使い回せ、モデルを直さずに動きだけ足せる。
// 再生するときは Animator が、モデルの骨（フレーム）と名前で対応させて付ける。
// Resources::LoadAnimationClip で読み込み、同じファイルは 1 つを共有する。
class AnimationClip
{
public:
	AnimationClip();
	~AnimationClip();

	AnimationClip(const AnimationClip&) = delete;
	AnimationClip& operator=(const AnimationClip&) = delete;

	/// <summary>
	/// ファイルを読み込む
	/// </summary>
	/// <param name="path">ファイルのパス</param>
	/// <returns>読み込めたか（アニメーションが 1 つも無ければ失敗）</returns>
	bool Load(const std::string& path);

	/// <summary>
	/// ファイルのパス
	/// </summary>
	/// <returns>パス</returns>
	const std::string& GetPath() const;

	/// <summary>
	/// DxLib のモデルハンドル（MV1AttachAnim の元として渡す）
	/// </summary>
	/// <returns>ハンドル</returns>
	int GetHandle() const;

	/// <summary>
	/// ファイルに入っているアニメーションの数
	/// </summary>
	/// <returns>アニメーションの数</returns>
	int GetAnimationCount() const;

	/// <summary>
	/// アニメーションの長さ（コマ）
	/// </summary>
	/// <param name="index">ファイルの中の番号</param>
	/// <returns>長さ（コマ）</returns>
	float GetLength(int index) const;

private:
	std::string path_;
	int handle_ = -1;
	int animationCount_ = 0;
};
