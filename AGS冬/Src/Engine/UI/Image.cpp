#include "Engine/UI/Image.h"

#include <cstring>
#include <DxLib.h>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Core/Resources.h"
#include "Engine/Math/Mathf.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

Image::Image(const std::string& texturePath)
{
	if (!texturePath.empty())
	{
		SetTexture(texturePath);
		SetNativeSize();
	}
}

const char* Image::GetTypeName() const
{
	return "Image";
}

void Image::RenderUI()
{
	if (color_.a <= 0.0f)
	{
		return;
	}

	float left = 0.0f;
	float top = 0.0f;
	float width = 0.0f;
	float height = 0.0f;
	GetScreenRect(left, top, width, height);

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(Mathf::Clamp01(color_.a) * 255.0f));
	if (textureHandle_ != -1)
	{
		SetDrawMode(DX_DRAWMODE_BILINEAR);
		SetDrawBright(
			static_cast<int>(Mathf::Clamp01(color_.r) * 255.0f),
			static_cast<int>(Mathf::Clamp01(color_.g) * 255.0f),
			static_cast<int>(Mathf::Clamp01(color_.b) * 255.0f));
		if (rotation_ == 0.0f)
		{
			DrawExtendGraphF(left, top, left + width, top + height, textureHandle_, TRUE);
		}
		else
		{
			// 四角の中心を軸に回す（DxLib は画面の下が +Y なので、時計回りが +。向きを反対にして渡す）
			int textureWidth = 0;
			int textureHeight = 0;
			GetGraphSize(textureHandle_, &textureWidth, &textureHeight);
			if (textureWidth > 0 && textureHeight > 0)
			{
				DrawRotaGraph3F(left + width * 0.5f, top + height * 0.5f,
					textureWidth * 0.5f, textureHeight * 0.5f,
					width / textureWidth, height / textureHeight,
					-rotation_ * Mathf::DEG2RAD, textureHandle_, TRUE);
			}
		}
		SetDrawBright(255, 255, 255);
		SetDrawMode(DX_DRAWMODE_NEAREST);
	}
	else
	{
		DrawBoxAA(left, top, left + width, top + height, color_.WithAlpha(1.0f).ToDxColor(), TRUE);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void Image::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	UIElement::OnInspectorGUI();
	char path[256] = {};
	strncpy_s(path, texturePath_.c_str(), _TRUNCATE);
	if (ImGui::InputText("画像", path, sizeof(path), ImGuiInputTextFlags_EnterReturnsTrue))
	{
		SetTexture(path);
	}
	if (textureHandle_ != -1 && ImGui::Button("画像の大きさに合わせる"))
	{
		SetNativeSize();
	}
	ImGui::ColorEdit4("色", &color_.r);
	ImGui::SliderFloat("回転(度)", &rotation_, -180.0f, 180.0f);
#endif
}

bool Image::SetTexture(const std::string& texturePath)
{
	texturePath_ = texturePath;
	textureHandle_ = texturePath.empty() ? -1 : Resources::LoadTexture(texturePath);
	return textureHandle_ != -1;
}

void Image::SetNativeSize()
{
	if (textureHandle_ == -1)
	{
		return;
	}
	int width = 0;
	int height = 0;
	GetGraphSize(textureHandle_, &width, &height);
	SetSize(Vector2(static_cast<float>(width), static_cast<float>(height)));
}

void Image::SetColor(const Color& color)
{
	color_ = color;
}

Color Image::GetColor() const
{
	return color_;
}

void Image::SetRotation(float degrees)
{
	rotation_ = degrees;
}

float Image::GetRotation() const
{
	return rotation_;
}
