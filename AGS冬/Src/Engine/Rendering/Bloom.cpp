#include "Engine/Rendering/Bloom.h"

#include <nlohmann/json.hpp>
#include <DxLib.h>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Rendering/Shader.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

Bloom::Bloom()
{
}

Bloom::~Bloom()
{
	ReleaseBuffers();
}

const char* Bloom::GetTypeName() const
{
	return "Bloom";
}

void Bloom::Awake()
{
	prefilterMaterial_.SetShader(Shader::FindPostEffect(PREFILTER_SHADER_NAME));
	blurMaterial_.SetShader(Shader::FindPostEffect(BLUR_SHADER_NAME));
	compositeMaterial_.SetShader(Shader::FindPostEffect(COMPOSITE_SHADER_NAME));
	LoadParameters();
}

void Bloom::OnDestroy()
{
	ReleaseBuffers();
}

void Bloom::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::SliderFloat("光り始める明るさ", &threshold_, 0.0f, 1.0f);
	ImGui::SliderFloat("境目のなめらかさ", &softKnee_, 0.0f, 1.0f);
	ImGui::SliderFloat("強さ", &intensity_, 0.0f, 3.0f);
	ImGui::SliderFloat("広がり", &scatter_, 0.0f, 3.0f);
	ImGui::SliderInt("ぼかす回数", &iterations_, 1, MAX_ITERATIONS);
	ImGui::Checkbox("光る部分だけ表示", &isDebugView_);
#endif
}

void Bloom::Render(int source, int destination)
{
	// 画面の大きさが変わっていたら、縮小用の画像を作り直す
	int width = 0;
	int height = 0;
	GetScreenSize(width, height);
	if (screens_[0] != -1 && (width != bufferWidth_ || height != bufferHeight_))
	{
		ReleaseBuffers();
	}
	if (screens_[0] == -1)
	{
		CreateBuffers();
	}
	if (screens_[0] == -1 || screens_[1] == -1)
	{
		Blit(source, destination);
		return;
	}

	// 縮小しながら明るいところだけ取り出す
	prefilterMaterial_.SetFloat("_Threshold", threshold_);
	prefilterMaterial_.SetFloat("_SoftKnee", softKnee_);
	Blit(source, screens_[0], prefilterMaterial_);

	// 横 → 縦の順にぼかす（くり返すほど広がる）
	const int iterations = iterations_ < 1 ? 1 : (iterations_ > MAX_ITERATIONS ? MAX_ITERATIONS : iterations_);
	for (int i = 0; i < iterations; ++i)
	{
		const float spread = scatter_ * static_cast<float>(i + 1);
		blurMaterial_.SetVector("_Direction", spread, 0.0f);
		Blit(screens_[0], screens_[1], blurMaterial_);
		blurMaterial_.SetVector("_Direction", 0.0f, spread);
		Blit(screens_[1], screens_[0], blurMaterial_);
	}

	// 元の画像に足す
	compositeMaterial_.SetTexture("_BloomTex", screens_[0]);
	compositeMaterial_.SetFloat("_Intensity", intensity_);
	compositeMaterial_.SetFloat("_DebugView", isDebugView_ ? 1.0f : 0.0f);
	Blit(source, destination, compositeMaterial_);
}

bool Bloom::HasParameters() const
{
	return true;
}

void Bloom::ToJson(nlohmann::json& json) const
{
	json["threshold"] = threshold_;
	json["softKnee"] = softKnee_;
	json["intensity"] = intensity_;
	json["scatter"] = scatter_;
	json["iterations"] = iterations_;
}

void Bloom::FromJson(const nlohmann::json& json)
{
	threshold_ = json.value("threshold", threshold_);
	softKnee_ = json.value("softKnee", softKnee_);
	intensity_ = json.value("intensity", intensity_);
	scatter_ = json.value("scatter", scatter_);
	iterations_ = json.value("iterations", iterations_);
}

void Bloom::SetThreshold(float threshold)
{
	threshold_ = threshold;
}

void Bloom::SetIntensity(float intensity)
{
	intensity_ = intensity;
}

void Bloom::CreateBuffers()
{
	int width = 0;
	int height = 0;
	GetScreenSize(width, height);
	bufferWidth_ = width;
	bufferHeight_ = height;
	screens_[0] = MakeScreen(width / DOWN_SCALE, height / DOWN_SCALE, FALSE);
	screens_[1] = MakeScreen(width / DOWN_SCALE, height / DOWN_SCALE, FALSE);
}

void Bloom::ReleaseBuffers()
{
	for (int& screen : screens_)
	{
		if (screen != -1)
		{
			DeleteGraph(screen);
			screen = -1;
		}
	}
}
