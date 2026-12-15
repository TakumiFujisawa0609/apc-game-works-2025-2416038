#include "Engine/Rendering/Material.h"

#include <algorithm>
#include <cstring>
#include <DxLib.h>
#include "Engine/Rendering/Graphics.h"
#include "Engine/Rendering/RenderQueue.h"
#include "Engine/Rendering/Shader.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

Material::Material()
{
}

Material::Material(Shader* shader)
	: shader_(shader)
{
}

Material::Material(const std::string& shaderName)
	: shader_(Shader::Find(shaderName))
{
}

void Material::SetShader(Shader* shader)
{
	shader_ = shader;
}

Shader* Material::GetShader() const
{
	return shader_;
}

const Shader* Material::GetActiveShader() const
{
	if (shader_ != nullptr && shader_->IsValid())
	{
		return shader_;
	}
	return Shader::GetErrorShader();
}

const RenderState& Material::GetRenderState() const
{
	return renderState_;
}

void Material::SetRenderState(const RenderState& renderState)
{
	renderState_ = renderState;
}

void Material::SetTransparent(bool isTransparent)
{
	renderState_.blendMode = isTransparent ? BLEND_MODE::ALPHA : BLEND_MODE::NO_BLEND;
	renderState_.isZWrite = !isTransparent;
	renderState_.renderQueue = isTransparent ? RenderQueue::TRANSPARENT_QUEUE : RenderQueue::OPAQUE_QUEUE;
}

void Material::SetBlendMode(BLEND_MODE blendMode)
{
	renderState_.blendMode = blendMode;
}

void Material::SetCullMode(CULL_MODE cullMode)
{
	renderState_.cullMode = cullMode;
}

void Material::SetZWrite(bool isZWrite)
{
	renderState_.isZWrite = isZWrite;
}

void Material::SetZTest(bool isZTest)
{
	renderState_.isZTest = isZTest;
}

void Material::SetWrapMode(TEXTURE_WRAP_MODE wrapMode)
{
	renderState_.wrapMode = wrapMode;
}

void Material::SetRenderQueue(int renderQueue)
{
	renderState_.renderQueue = renderQueue;
}

void Material::SetFloat(const std::string& name, float value)
{
	values_[name] = { value, 0.0f, 0.0f, 0.0f };
}

float Material::GetFloat(const std::string& name) const
{
	return GetValue(name)[0];
}

void Material::SetColor(const std::string& name, const Color& color)
{
	values_[name] = { color.r, color.g, color.b, color.a };
}

Color Material::GetColor(const std::string& name) const
{
	const std::array<float, 4> value = GetValue(name);
	return Color(value[0], value[1], value[2], value[3]);
}

void Material::SetVector(const std::string& name, float x, float y, float z, float w)
{
	values_[name] = { x, y, z, w };
}

std::array<float, 4> Material::GetVector(const std::string& name) const
{
	return GetValue(name);
}

void Material::SetTexture(const std::string& name, int graphHandle)
{
	if (graphHandle == -1)
	{
		textures_.erase(name);
		return;
	}
	textures_[name] = graphHandle;
}

int Material::GetTexture(const std::string& name) const
{
	const auto found = textures_.find(name);
	return found != textures_.end() ? found->second : -1;
}

bool Material::HasProperty(const std::string& name) const
{
	return shader_ != nullptr && shader_->FindProperty(name) != nullptr;
}

int Material::Apply() const
{
	const Shader* shader = GetActiveShader();
	SetUseVertexShader(shader->GetVertexShaderHandle());
	SetUsePixelShader(shader->GetPixelShaderHandle());

	// MaterialBuffer に値を詰める（シェーダーが調べた位置に、設定した値か初期値を書く）
	const ConstantBuffer& buffer = shader->GetMaterialBuffer();
	if (buffer.IsValid())
	{
		unsigned char* data = static_cast<unsigned char*>(buffer.GetData());
		std::memset(data, 0, static_cast<size_t>(buffer.GetSize()));
		for (const ShaderProperty& property : shader->GetProperties())
		{
			const size_t size = sizeof(float) * static_cast<size_t>(property.componentCount);
			if (property.offset < 0 || static_cast<size_t>(property.offset) + size > static_cast<size_t>(buffer.GetSize()))
			{
				continue;
			}
			const auto found = values_.find(property.name);
			const std::array<float, 4>& value = found != values_.end() ? found->second : property.defaultValue;
			std::memcpy(data + property.offset, value.data(), size);
		}
		buffer.Update();
		buffer.Bind(Graphics::MATERIAL_BUFFER_SLOT);
	}

	// テクスチャ（設定していなければ白）
	int textureSlotEnd = 0;
	for (const ShaderTextureSlot& texture : shader->GetTextureSlots())
	{
		const int handle = GetTexture(texture.name);
		SetUseTextureToShader(texture.slot, handle != -1 ? handle : Graphics::GetWhiteTexture());
		textureSlotEnd = (std::max)(textureSlotEnd, texture.slot + 1);
	}
	return textureSlotEnd;
}

void Material::DrawInspector(const char* label)
{
#ifdef USE_DEBUG_TOOLS
	ImGui::PushID(this);
	if (!ImGui::TreeNodeEx(label, ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::PopID();
		return;
	}

	// シェーダー（Resource/Shader の .pso から選ぶ。選んだときに読み込む。ポストエフェクトならポストエフェクトの中から）
	const bool isPostEffect = shader_ != nullptr && shader_->IsPostEffect();
	const std::string currentName = shader_ != nullptr ? shader_->GetName() : "(なし)";
	if (ImGui::BeginCombo("シェーダー", currentName.c_str()))
	{
		for (const std::string& name : isPostEffect ? Shader::FindPostEffectNames() : Shader::FindShaderNames())
		{
			const bool isSelected = shader_ != nullptr && shader_->GetName() == name;
			if (ImGui::Selectable(name.c_str(), isSelected))
			{
				SetShader(isPostEffect ? Shader::FindPostEffect(name) : Shader::Find(name));
			}
		}
		ImGui::EndCombo();
	}
	if (shader_ == nullptr || !shader_->IsValid())
	{
		ImGui::TextColored(ImVec4(1.0f, 0.4f, 1.0f, 1.0f), "シェーダーを使えないため、マゼンタで描いています");
	}
	else if (shader_->HasError())
	{
		ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.3f, 1.0f), "最後の読み直しに失敗（前のものを使用中）");
	}

	// 描くときの設定
	RenderState state = GetRenderState();
	const char* blendNames[] = { "なし（不透明）", "アルファ", "加算", "乗算" };
	int blendIndex = static_cast<int>(state.blendMode);
	if (ImGui::Combo("ブレンド", &blendIndex, blendNames, IM_ARRAYSIZE(blendNames)))
	{
		SetBlendMode(static_cast<BLEND_MODE>(blendIndex));
	}
	const char* cullNames[] = { "裏面", "表面", "なし（両面）" };
	int cullIndex = static_cast<int>(state.cullMode);
	if (ImGui::Combo("消す面", &cullIndex, cullNames, IM_ARRAYSIZE(cullNames)))
	{
		SetCullMode(static_cast<CULL_MODE>(cullIndex));
	}
	if (ImGui::Checkbox("Z 書き込み", &state.isZWrite))
	{
		SetZWrite(state.isZWrite);
	}
	ImGui::SameLine();
	if (ImGui::Checkbox("Z テスト", &state.isZTest))
	{
		SetZTest(state.isZTest);
	}
	ImGui::SameLine();
	bool isClamp = state.wrapMode == TEXTURE_WRAP_MODE::CLAMP;
	if (ImGui::Checkbox("端をのばす", &isClamp))
	{
		SetWrapMode(isClamp ? TEXTURE_WRAP_MODE::CLAMP : TEXTURE_WRAP_MODE::REPEAT);
	}
	if (ImGui::InputInt("描画順", &state.renderQueue, 100))
	{
		SetRenderQueue(state.renderQueue);
	}
	if (ImGui::SmallButton("不透明にする"))
	{
		SetTransparent(false);
	}
	ImGui::SameLine();
	if (ImGui::SmallButton("半透明にする"))
	{
		SetTransparent(true);
	}

	// 値（シェーダーのリフレクションから自動で並べる）
	const Shader* shader = GetActiveShader();
	for (const ShaderProperty& property : shader->GetProperties())
	{
		std::array<float, 4> value = GetValue(property.name);
		bool isChanged = false;
		switch (property.type)
		{
		case SHADER_PROPERTY_TYPE::SCALAR:
			isChanged = ImGui::DragFloat(property.name.c_str(), &value[0], 0.01f);
			break;

		case SHADER_PROPERTY_TYPE::COLOR:
			isChanged = property.componentCount >= 4
				? ImGui::ColorEdit4(property.name.c_str(), value.data(), ImGuiColorEditFlags_Float)
				: ImGui::ColorEdit3(property.name.c_str(), value.data(), ImGuiColorEditFlags_Float);
			break;

		case SHADER_PROPERTY_TYPE::VECTOR4:
			isChanged = ImGui::DragScalarN(property.name.c_str(), ImGuiDataType_Float, value.data(), property.componentCount, 0.01f);
			break;
		}
		if (isChanged)
		{
			values_[property.name] = value;
		}
	}
	for (const ShaderTextureSlot& texture : shader->GetTextureSlots())
	{
		const int handle = GetTexture(texture.name);
		if (handle == -1)
		{
			ImGui::TextDisabled("%s (t%d): なし（白）", texture.name.c_str(), texture.slot);
		}
		else
		{
			ImGui::Text("%s (t%d): ハンドル %d", texture.name.c_str(), texture.slot, handle);
		}
	}

	ImGui::TreePop();
	ImGui::PopID();
#else
	(void)label;
#endif
}

std::array<float, 4> Material::GetValue(const std::string& name) const
{
	const auto found = values_.find(name);
	if (found != values_.end())
	{
		return found->second;
	}
	if (shader_ != nullptr)
	{
		if (const ShaderProperty* property = shader_->FindProperty(name))
		{
			return property->defaultValue;
		}
	}
	return { 0.0f, 0.0f, 0.0f, 0.0f };
}
