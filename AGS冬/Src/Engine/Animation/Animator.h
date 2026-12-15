#pragma once

#include <string>
#include <vector>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Rendering/Mesh.h"
#include "Engine/Rendering/MeshVertex.h"
#include "Engine/Scene/Component.h"

class AnimationClip;
class Model;

// モデルのアニメーションを再生する（Unity の Animator / Animation 相当）
// 同じ GameObject の MeshRenderer のモデルを複製して動かし、動いた形を自分の Mesh に写す。
// MeshRenderer はその Mesh を、マテリアル（自作のシェーダー）で描く。
// 再生できるアニメーション（クリップ）は 2 種類：
//   ・モデルファイルに入っているもの（.mv1 / .x / .pmx / .fbx など）
//   ・AddClip で足した、アニメーションだけの別ファイル（Mixamo の書き出しなど。骨の名前で対応させる）
// 番号はモデルのものが先、AddClip で足したものが後に並ぶ。名前か番号で選ぶ。くり返すかはクリップごとに持つ。
// 切り替えるときは前のアニメーションと混ぜながら移る（クロスフェード）。
// 形の計算は CPU で行う（DxLib の参照用メッシュ）。たくさんのキャラを動かすと重くなるので注意。
class Animator : public Component
{
public:
	// アニメーションの時間の単位を秒に直すための値（1 秒が何コマか。DxLib のモデルの多くは 30）
	static constexpr float DEFAULT_FRAME_RATE = 30.0f;

	// クロスフェードの既定の長さ（秒）
	static constexpr float DEFAULT_FADE_TIME = 0.2f;

	Animator();
	~Animator() override;

	const char* GetTypeName() const override;
	void Start() override;
	void Update() override;
	void OnDestroy() override;
	void OnInspectorGUI() override;

	/// <summary>
	/// アニメーションだけのファイルを、名前を付けてクリップとして足す（モデルの骨と名前で対応させる）
	/// </summary>
	/// <param name="clipName">クリップの名前（Play で使う）</param>
	/// <param name="path">ファイルのパス</param>
	/// <param name="isLoop">くり返すか</param>
	/// <returns>読み込めたら true</returns>
	bool AddClip(const std::string& clipName, const std::string& path, bool isLoop = true);

	/// <summary>
	/// 名前のクリップがあるか（モデルの準備前は AddClip で足したものだけ）
	/// </summary>
	/// <param name="clipName">クリップの名前</param>
	/// <returns>あれば true</returns>
	bool HasClip(const std::string& clipName) const;

	/// <summary>
	/// 名前でアニメーションを再生する（同じものを再生中なら何もしない）
	/// </summary>
	/// <param name="clipName">アニメーションの名前</param>
	/// <param name="fadeTime">前のアニメーションから移る時間（秒。0 ならすぐ切り替える）</param>
	/// <returns>見つかったら true</returns>
	bool Play(const std::string& clipName, float fadeTime = DEFAULT_FADE_TIME);

	/// <summary>
	/// 番号でアニメーションを再生する（同じものを再生中なら何もしない）
	/// </summary>
	/// <param name="clipIndex">アニメーションの番号</param>
	/// <param name="fadeTime">前のアニメーションから移る時間（秒。0 ならすぐ切り替える）</param>
	/// <returns>番号が正しければ true</returns>
	bool Play(int clipIndex, float fadeTime = DEFAULT_FADE_TIME);

	/// <summary>
	/// アニメーションを止めて、読み込んだときの姿勢に戻す
	/// </summary>
	void Stop();

	/// <summary>
	/// アニメーションの数
	/// </summary>
	/// <returns>数（モデルが無ければ 0）</returns>
	int GetClipCount() const;

	/// <summary>
	/// アニメーションの名前
	/// </summary>
	/// <param name="clipIndex">番号</param>
	/// <returns>名前（番号が範囲外なら空）</returns>
	std::string GetClipName(int clipIndex) const;

	/// <summary>
	/// 再生中のアニメーションの番号
	/// </summary>
	/// <returns>番号（再生していなければ -1）</returns>
	int GetCurrentClip() const;

	/// <summary>
	/// 再生中のアニメーションの名前
	/// </summary>
	/// <returns>名前（再生していなければ空）</returns>
	std::string GetCurrentClipName() const;

	/// <summary>
	/// 再生位置（秒）
	/// </summary>
	/// <returns>再生位置</returns>
	float GetTime() const;

	/// <summary>
	/// 再生位置を変える
	/// </summary>
	/// <param name="time">再生位置（秒）</param>
	void SetTime(float time);

	/// <summary>
	/// 再生中のアニメーションの長さ（秒）
	/// </summary>
	/// <returns>長さ（再生していなければ 0）</returns>
	float GetLength() const;

	/// <summary>
	/// くり返さないアニメーションが最後まで行ったか
	/// </summary>
	/// <returns>最後まで行ったら true</returns>
	bool IsFinished() const;

	/// <summary>
	/// 再生の速さを変える
	/// </summary>
	/// <param name="speed">倍率（1 でふつう。負なら逆再生）</param>
	void SetSpeed(float speed);

	/// <summary>
	/// 再生の速さ
	/// </summary>
	/// <returns>倍率</returns>
	float GetSpeed() const;

	/// <summary>
	/// 再生中のクリップをくり返すかを変える
	/// </summary>
	/// <param name="isLoop">くり返すなら true</param>
	void SetLoop(bool isLoop);

	/// <summary>
	/// 再生中のクリップをくり返すか
	/// </summary>
	/// <returns>くり返すなら true（再生していなければ true）</returns>
	bool IsLoop() const;

	/// <summary>
	/// 一時停止するかを変える
	/// </summary>
	/// <param name="isPaused">止めるなら true</param>
	void SetPaused(bool isPaused);

	/// <summary>
	/// 一時停止しているか
	/// </summary>
	/// <returns>止めていれば true</returns>
	bool IsPaused() const;

	/// <summary>
	/// 1 秒が何コマかを変える（モデルによって違うとき用）
	/// </summary>
	/// <param name="frameRate">1 秒のコマ数</param>
	void SetFrameRate(float frameRate);

	/// <summary>
	/// アニメーションさせた形（MeshRenderer が描く）
	/// </summary>
	/// <returns>形（まだ準備できていなければ nullptr）</returns>
	const Mesh* GetMesh() const;

private:
	// クリップ 1 つ分
	struct Clip
	{
		// 名前
		std::string name;

		// アニメーションの元（nullptr ならモデル自身に入っているもの）
		const AnimationClip* source = nullptr;

		// 元のファイルの中での番号
		int animationIndex = 0;

		// くり返すか
		bool isLoop = true;
	};

	/// <summary>
	/// 名前からクリップの番号を探す
	/// </summary>
	/// <param name="clipName">クリップの名前</param>
	/// <returns>番号（無ければ -1）</returns>
	int FindClip(const std::string& clipName) const;

	/// <summary>
	/// クリップの一覧を作り直す（モデルのもの + AddClip で足したもの）
	/// </summary>
	void RebuildClips();

	/// <summary>
	/// クリップをくり返すか
	/// </summary>
	/// <param name="clipIndex">番号</param>
	/// <returns>くり返すなら true</returns>
	bool IsClipLoop(int clipIndex) const;

	// 再生中のアニメーション 1 つ分（クロスフェード中は 2 つ持つ）
	struct Layer
	{
		// DxLib のアタッチ番号（-1 なら無し）
		int attachIndex = -1;

		// アニメーションの番号
		int clipIndex = -1;

		// 再生位置（コマ）
		float time = 0.0f;

		// 長さ（コマ）
		float length = 0.0f;
	};

	/// <summary>
	/// MeshRenderer のモデルを複製して動かせるようにする（モデルが変わっていたら作り直す）
	/// </summary>
	/// <returns>準備できたら true</returns>
	bool Bind();

	/// <summary>
	/// 複製したモデルを消す
	/// </summary>
	void Release();

	/// <summary>
	/// 再生位置を進める
	/// </summary>
	/// <param name="deltaTime">経過時間（秒）</param>
	void Advance(float deltaTime);

	/// <summary>
	/// 1 つのアニメーションの再生位置を進める
	/// </summary>
	/// <param name="layer">アニメーション</param>
	/// <param name="frames">進めるコマ数</param>
	/// <param name="isLoop">くり返すか</param>
	/// <returns>くり返さないときに最後まで行ったら true</returns>
	static bool AdvanceLayer(Layer& layer, float frames, bool isLoop);

	/// <summary>
	/// 今の再生位置の姿勢を計算して、Mesh の頂点に写す
	/// </summary>
	void ApplyPose();

	/// <summary>
	/// アニメーションを外す
	/// </summary>
	/// <param name="layer">アニメーション</param>
	void Detach(Layer& layer);

	const Model* model_ = nullptr;
	int modelHandle_ = -1;
	Mesh mesh_;
	std::vector<MeshVertex> vertices_;
	bool hasPose_ = false;
	bool isPoseDirty_ = true;

	// 再生できるクリップ（モデルのもの + 足したもの）と、AddClip で足したもの
	std::vector<Clip> clips_;
	std::vector<Clip> addedClips_;

	Layer current_;
	Layer previous_;
	float fadeTime_ = 0.0f;
	float fadeElapsed_ = 0.0f;

	float speed_ = 1.0f;
	float frameRate_ = DEFAULT_FRAME_RATE;
	bool isPaused_ = false;
	bool isFinished_ = false;

	// モデルの準備ができる前に Play されたときの、再生したいアニメーション
	std::string pendingClipName_;
	int pendingClipIndex_ = -1;
};
