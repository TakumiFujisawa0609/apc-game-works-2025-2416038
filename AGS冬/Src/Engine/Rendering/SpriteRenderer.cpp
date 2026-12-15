#include "Engine/Rendering/SpriteRenderer.h"

#include <cmath>
#include <cstring>
#include <DxLib.h>
#include "Engine/Core/Resources.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Rendering/Graphics.h"
#include "Engine/Rendering/RenderQueue.h"
#include "Engine/Rendering/RenderView.h"
#include "Engine/Rendering/PrimitiveMesh.h"
#include "Engine/Rendering/Shader.h"
#include "Engine/Scene/Transform.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

SpriteRenderer::SpriteRenderer(const std::string& texturePath, float pixelsPerUnit)
	: pixelsPerUnit_(pixelsPerUnit)
	, material_(Shader::SPRITE)
{
	// 半透明として後から描く・両面を描く・テクスチャの端をのばす
	material_.SetTransparent(true);
	material_.SetCullMode(CULL_MODE::OFF);
	material_.SetWrapMode(TEXTURE_WRAP_MODE::CLAMP);
	if (!texturePath.empty())
	{
		SetTexture(texturePath);
	}
}

const char* SpriteRenderer::GetTypeName() const
{
	return "SpriteRenderer";
}

Bounds SpriteRenderer::GetBounds() const
{
	if (textureHandle_ == -1 || pixelsPerUnit_ <= 0.0f)
	{
		return Bounds();
	}
	const Transform* transform = GetTransform();
	const Vector3 scale = transform->GetLossyScale();
	const float width = Mathf::Abs(static_cast<float>(textureWidth_) / pixelsPerUnit_ * scale.x);
	const float height = Mathf::Abs(static_cast<float>(textureHeight_) / pixelsPerUnit_ * scale.y);

	// ビルボードはカメラによって向きが変わるので、どの向きでも入るよう「基準点から一番遠い角までの距離」で囲む
	const float reachX = Mathf::Max(pivot_.x, 1.0f - pivot_.x) * width;
	const float reachY = Mathf::Max(pivot_.y, 1.0f - pivot_.y) * height;
	const float reach = std::sqrt(reachX * reachX + reachY * reachY);
	return Bounds::FromCenterExtents(transform->GetPosition(), Vector3(reach, reach, reach));
}

void SpriteRenderer::CollectDrawCommands(const RenderView& view, const Bounds& worldBounds, RenderQueue& queue)
{
	if (textureHandle_ == -1 || pixelsPerUnit_ <= 0.0f)
	{
		return;
	}

	const Transform* transform = GetTransform();
	const Vector3 scale = transform->GetLossyScale();
	const float width = static_cast<float>(textureWidth_) / pixelsPerUnit_ * scale.x;
	const float height = static_cast<float>(textureHeight_) / pixelsPerUnit_ * scale.y;

	// 板の横・縦・表の向き（ビルボードならカメラに合わせる）
	Vector3 right = transform->GetRight();
	Vector3 up = transform->GetUp();
	Vector3 normal = -transform->GetForward();
	if (isBillboard_)
	{
		right = view.right;
		up = view.up;
		normal = -view.forward;
	}

	// 1×1 の板（中心が原点）を、基準点が Transform の位置に来るよう動かして広げる。左右反転は X 軸を逆にする
	const Vector3 center = transform->GetPosition()
		+ right * ((0.5f - pivot_.x) * width)
		+ up * ((0.5f - pivot_.y) * height);
	const MATRIX matrix = Graphics::MakeMatrix(right * (isFlipX_ ? -width : width), up * height, -normal, center);

	material_.SetTexture(Material::MAIN_TEXTURE, textureHandle_);
	material_.SetColor(Material::BASE_COLOR, color_);
	queue.Add(PrimitiveMesh::GetQuad(), 0, material_, matrix, center);
}

void SpriteRenderer::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	char path[256] = {};
	strncpy_s(path, texturePath_.c_str(), _TRUNCATE);
	if (ImGui::InputText("画像", path, sizeof(path), ImGuiInputTextFlags_EnterReturnsTrue))
	{
		SetTexture(path);
	}
	if (textureHandle_ == -1)
	{
		ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "画像がありません（Enter で読込）");
	}
	else
	{
		ImGui::Text("%d × %d ピクセル", textureWidth_, textureHeight_);
	}
	ImGui::ColorEdit4("色", &color_.r);
	ImGui::DragFloat("Pixels Per Unit", &pixelsPerUnit_, 1.0f, 1.0f, 10000.0f);
	ImGui::SliderFloat2("基準点", &pivot_.x, 0.0f, 1.0f);
	ImGui::Checkbox("ビルボード（カメラの方を向く）", &isBillboard_);
	ImGui::Checkbox("左右反転", &isFlipX_);
	material_.DrawInspector("マテリアル");
#endif
}

Material& SpriteRenderer::GetMaterial()
{
	return material_;
}

bool SpriteRenderer::SetTexture(const std::string& texturePath)
{
	texturePath_ = texturePath;
	textureHandle_ = Resources::LoadTexture(texturePath);
	textureWidth_ = 0;
	textureHeight_ = 0;
	if (textureHandle_ == -1)
	{
		return false;
	}
	GetGraphSize(textureHandle_, &textureWidth_, &textureHeight_);
	return true;
}

void SpriteRenderer::SetColor(const Color& color)
{
	color_ = color;
}

Color SpriteRenderer::GetColor() const
{
	return color_;
}

void SpriteRenderer::SetBillboard(bool isBillboard)
{
	isBillboard_ = isBillboard;
}

void SpriteRenderer::SetPivot(const Vector2& pivot)
{
	pivot_ = pivot;
}

void SpriteRenderer::SetPixelsPerUnit(float pixelsPerUnit)
{
	pixelsPerUnit_ = pixelsPerUnit;
}

void SpriteRenderer::SetFlipX(bool isFlipX)
{
	isFlipX_ = isFlipX;
}
