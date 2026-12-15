#pragma once

#include "Engine/Rendering/Material.h"
#include "Engine/Rendering/PostEffect.h"

// ブルーム（明るいところがにじんで光って見える。Unity の Bloom 相当）
// 縮小しながら明るいところだけ取り出す → 横・縦にぼかす（くり返す）→ 元の画像に足す、の順に処理する。
// シェーダーは Src/Engine/Shader/PostEffect/Bloom*PS.hlsl。
class Bloom : public PostEffect
{
public:
	Bloom();
	~Bloom() override;

	const char* GetTypeName() const override;
	void Awake() override;
	void OnDestroy() override;
	void OnInspectorGUI() override;
	void Render(int source, int destination) override;

	bool HasParameters() const override;
	void ToJson(nlohmann::json& json) const override;
	void FromJson(const nlohmann::json& json) override;

	/// <summary>
	/// 光り始める明るさを設定する
	/// </summary>
	/// <param name="threshold">明るさ（0〜1。色のいちばん明るい成分で比べる）</param>
	void SetThreshold(float threshold);

	/// <summary>
	/// 強さを設定する
	/// </summary>
	/// <param name="intensity">強さ（足すときの倍率）</param>
	void SetIntensity(float intensity);

private:
	// 縮小する割合（ぼかしを軽く・広くするため）
	static constexpr int DOWN_SCALE = 4;

	// ぼかしをくり返す最大回数
	static constexpr int MAX_ITERATIONS = 6;

	// 明るいところを取り出すシェーダー
	static constexpr const char* PREFILTER_SHADER_NAME = "BloomPrefilter";

	// ぼかすシェーダー
	static constexpr const char* BLUR_SHADER_NAME = "BloomBlur";

	// 元の画像に足すシェーダー
	static constexpr const char* COMPOSITE_SHADER_NAME = "BloomComposite";

	/// <summary>
	/// 作業用の画像を作る
	/// </summary>
	void CreateBuffers();

	/// <summary>
	/// 作業用の画像を消す
	/// </summary>
	void ReleaseBuffers();

	float threshold_ = 0.8f;
	float softKnee_ = 0.5f;
	float intensity_ = 0.7f;
	float scatter_ = 1.0f;
	int iterations_ = 2;
	bool isDebugView_ = false;

	int screens_[2] = { -1, -1 };
	int bufferWidth_ = 0;
	int bufferHeight_ = 0;
	Material prefilterMaterial_;
	Material blurMaterial_;
	Material compositeMaterial_;
};
