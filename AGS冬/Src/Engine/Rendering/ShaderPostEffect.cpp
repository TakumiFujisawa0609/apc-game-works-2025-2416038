#include "Engine/Rendering/ShaderPostEffect.h"

#include "Engine/Rendering/Shader.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

ShaderPostEffect::ShaderPostEffect(const std::string& shaderName)
{
	SetShader(shaderName);
}

const char* ShaderPostEffect::GetTypeName() const
{
	return "ShaderPostEffect";
}

void ShaderPostEffect::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	// シェーダーが決まっていなければ、ここで選ぶ（決まっていればマテリアルの欄で変えられる）
	if (material_.GetShader() == nullptr)
	{
		if (ImGui::BeginCombo("シェーダー", "(なし)"))
		{
			for (const std::string& name : Shader::FindPostEffectNames())
			{
				if (ImGui::Selectable(name.c_str()))
				{
					SetShader(name);
				}
			}
			ImGui::EndCombo();
		}
		return;
	}
	material_.DrawInspector("マテリアル");
#endif
}

void ShaderPostEffect::Render(int source, int destination)
{
	if (material_.GetShader() == nullptr)
	{
		Blit(source, destination);
		return;
	}
	Blit(source, destination, material_);
}

void ShaderPostEffect::SetShader(const std::string& shaderName)
{
	material_.SetShader(shaderName.empty() ? nullptr : Shader::FindPostEffect(shaderName));
}

std::string ShaderPostEffect::GetShaderName() const
{
	const Shader* shader = material_.GetShader();
	return shader != nullptr ? shader->GetName() : std::string();
}

Material& ShaderPostEffect::GetMaterial()
{
	return material_;
}
