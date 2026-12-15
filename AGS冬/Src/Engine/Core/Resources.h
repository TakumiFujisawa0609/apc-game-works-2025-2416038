#pragma once

#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <vector>

class AudioClip;
class AnimationClip;
class Model;

// 画像・モデル・フォントの読み込みとキャッシュ（Unity の Resources 相当）
// 同じファイルは 1 回だけ読み込み、ハンドルを使い回す。パスは作業フォルダ（Game/）からの相対パス（UTF-8）。
// ここで返すハンドルは共有なので、使う側で削除しないこと（全部まとめて UnloadAll で消す）。
class Resources
{
public:
	// フォントの既定の太さ（DxLib の 0〜9）
	static constexpr int DEFAULT_FONT_THICKNESS = 5;

	/// <summary>
	/// 画像を読み込む（png / jpg / bmp など）
	/// </summary>
	/// <param name="path">ファイルのパス</param>
	/// <returns>グラフィックハンドル（失敗したら -1。エラーをログに出す）</returns>
	static int LoadTexture(const std::string& path);

	/// <summary>
	/// モデルを読み込む（mv1 / x / mqo / pmx / fbx など DxLib が読めるもの）
	/// 頂点と三角形は Mesh になり、MeshRenderer が自作シェーダーで描く。1 つのモデルを何か所に置いても共有する。
	/// </summary>
	/// <param name="path">ファイルのパス</param>
	/// <returns>モデル（失敗したら nullptr。エラーをログに出す）</returns>
	static Model* LoadModel(const std::string& path);

	/// <summary>
	/// アニメーションだけのファイルを読み込む（Animator::AddClip で使う。同じファイルは共有する）
	/// </summary>
	/// <param name="path">ファイルのパス</param>
	/// <returns>アニメーション（失敗したら nullptr。エラーをログに出す）</returns>
	static AnimationClip* LoadAnimationClip(const std::string& path);

	/// <summary>
	/// 音を読み込む（同じパスは 1 回だけ読み込んで使い回す）
	/// </summary>
	/// <param name="path">ファイルのパス（UTF-8）</param>
	/// <returns>音（失敗したら nullptr）</returns>
	static AudioClip* LoadAudioClip(const std::string& path);

	/// <summary>
	/// フォントを取得する（同じ名前・大きさ・太さ・縁取りなら使い回す）
	/// </summary>
	/// <param name="size">文字の大きさ（ピクセル）</param>
	/// <param name="thickness">太さ（0〜9）</param>
	/// <param name="edgeSize">縁取りの太さ（ピクセル。0 なら縁取りなし）</param>
	/// <param name="fontName">フォントの名前（UTF-8。空なら既定のフォント）</param>
	/// <returns>フォントハンドル（失敗したら -1）</returns>
	static int GetFont(int size, int thickness = DEFAULT_FONT_THICKNESS, int edgeSize = 0, const std::string& fontName = "");

	/// <summary>
	/// フォントファイル（ttf / otf）をこのアプリの中だけで使えるようにする（PC にはインストールしない）
	/// 読み込んだ後は、ファイルの中のフォントの名前（ファミリー名）で GetFont に渡す。
	/// </summary>
	/// <param name="path">ファイルのパス（UTF-8）</param>
	/// <returns>使えるようになったら true</returns>
	static bool AddFontFile(const std::string& path);

	/// <summary>
	/// その名前のフォントが使えるか（PC に入っている、または AddFontFile で読み込んだ）
	/// フォントが無いと DxLib は黙って別のフォントで描くので、使う前にこれで確かめる。
	/// </summary>
	/// <param name="fontName">フォントの名前（UTF-8）</param>
	/// <returns>使えるなら true</returns>
	static bool IsFontAvailable(const std::string& fontName);

	/// <summary>
	/// 画像を裏で読み込み始める（先読み。もう読んであるもの・読んでいる途中のものは何もしない）
	/// 読み終える前に LoadTexture で受け取ってもよい（そのハンドルを使うと、読み終えるまで待つ）。
	/// </summary>
	/// <param name="path">ファイルのパス</param>
	static void PreloadTexture(const std::string& path);

	/// <summary>
	/// モデルを裏で読み込み始める（先読み）
	/// 読み終える前に LoadModel を呼ぶと、その場で読み終えるまで待つ。
	/// </summary>
	/// <param name="path">ファイルのパス</param>
	static void PreloadModel(const std::string& path);

	/// <summary>
	/// 音を裏で読み込み始める（先読み）
	/// </summary>
	/// <param name="path">ファイルのパス</param>
	static void PreloadAudioClip(const std::string& path);

	/// <summary>
	/// 先読みの進み具合を調べ、読み終えたものを仕上げる（モデルのメッシュ作りなど。SceneManager が毎フレーム呼ぶ）
	/// </summary>
	static void UpdatePreload();

	/// <summary>
	/// 先読みの途中か
	/// </summary>
	/// <returns>読み終えていないものがあれば true</returns>
	static bool IsPreloading();

	/// <summary>
	/// 先読みの進み具合（今まとめて頼んだ分のうち、読み終えた割合）
	/// </summary>
	/// <returns>0〜1（何も頼んでいなければ 1）</returns>
	static float GetPreloadProgress();

	/// <summary>
	/// 読み込んだものを全部消す（Application が終了時に呼ぶ）
	/// </summary>
	static void UnloadAll();

private:
	// 先読みしているものの種類
	enum class PRELOAD_TYPE
	{
		TEXTURE,
		MODEL,
		AUDIO,
	};

	// 先読みしているもの
	struct PreloadEntry
	{
		PRELOAD_TYPE type = PRELOAD_TYPE::TEXTURE;
		std::string path;
		int handle = -1;	// DxLib のハンドル（読み終えたかを CheckHandleASyncLoad で調べる）
	};

	/// <summary>
	/// 先読みを頼む（進み具合の数え始めと、一覧への追加）
	/// </summary>
	/// <param name="type">種類</param>
	/// <param name="path">パス</param>
	/// <param name="handle">ハンドル</param>
	static void AddPreload(PRELOAD_TYPE type, const std::string& path, int handle);

	/// <summary>
	/// 先読みしているモデルを仕上げて、読み込み済みにする
	/// </summary>
	/// <param name="path">パス</param>
	/// <returns>モデル（失敗したら nullptr）</returns>
	static Model* FinishPreloadedModel(const std::string& path);

	/// <summary>
	/// 先読みに失敗したものを、読み込み済みの一覧から外す（次に読むときにもう一度試せるように）
	/// </summary>
	/// <param name="entry">失敗したもの</param>
	static void DiscardFailedPreload(const PreloadEntry& entry);

	// 既定のフォントの名前
	static constexpr const char* DEFAULT_FONT_NAME = "メイリオ";

	static std::map<std::string, int> textures_;
	static std::map<std::string, std::unique_ptr<Model>> models_;
	static std::map<std::string, std::unique_ptr<AnimationClip>> animationClips_;
	static std::map<std::string, std::unique_ptr<AudioClip>> audioClips_;
	static std::map<std::tuple<std::string, int, int, int>, int> fonts_;
	static std::map<std::string, bool> fontFiles_;	// AddFontFile で読み込んだファイル
	static std::map<std::string, std::unique_ptr<Model>> loadingModels_;	// 先読み中のモデル（仕上げる前）
	static std::vector<PreloadEntry> preloads_;		// 読み終えていない先読み
	static int preloadTotal_;						// 今まとめて頼んだ数
	static int preloadDone_;						// そのうち読み終えた数
};
