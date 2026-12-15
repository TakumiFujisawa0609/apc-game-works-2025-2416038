#pragma once

#include <string>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Rendering/Material.h"
#include "Engine/Rendering/PostEffect.h"

// シェーダー 1 つで画面全体を加工するポストエフェクト（C++ を書かずに自作のポストエフェクトを足せる）
// Src/Engine/Shader/PostEffect/ に 名前PS.hlsl を書いてビルドし、メインカメラに AddComponent<ShaderPostEffect>("名前") する。
// HLSL の MaterialBuffer の値はインスペクタで調整でき、C++ からは GetMaterial() で設定する。
class ShaderPostEffect : public PostEffect
{
public:
	/// <summary>
	/// シェーダーの名前を指定して作る
	/// </summary>
	/// <param name="shaderName">シェーダーの名前（Shader::FindPostEffect で探す。空なら何もしない＝そのまま写す）</param>
	explicit ShaderPostEffect(const std::string& shaderName = "");

	const char* GetTypeName() const override;
	void OnInspectorGUI() override;
	void Render(int source, int destination) override;

	/// <summary>
	/// シェーダーを差し替える（設定した値は残る）
	/// </summary>
	/// <param name="shaderName">シェーダーの名前（空ならシェーダーを外す）</param>
	void SetShader(const std::string& shaderName);

	/// <summary>
	/// シェーダーの名前
	/// </summary>
	/// <returns>名前（シェーダーが無ければ空）</returns>
	std::string GetShaderName() const;

	/// <summary>
	/// マテリアル（値を設定したいとき用）
	/// </summary>
	/// <returns>マテリアル</returns>
	Material& GetMaterial();

private:
	Material material_;
};
