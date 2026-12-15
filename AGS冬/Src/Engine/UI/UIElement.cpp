#include "Engine/UI/UIElement.h"

#include <DxLib.h>
#include "Engine/Core/EngineConfig.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

UIElement::UIElement()
{
}

void UIElement::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::SliderFloat2("アンカー", &anchor_.x, 0.0f, 1.0f);
	ImGui::DragFloat2("位置", &anchoredPosition_.x, 1.0f);
	ImGui::DragFloat2("大きさ", &size_.x, 1.0f, 0.0f, 4096.0f);
	ImGui::SliderFloat2("基準点", &pivot_.x, 0.0f, 1.0f);
	ImGui::DragInt("描く順番", &sortingOrder_);
	ImGui::Separator();
#endif
}

void UIElement::SetAnchor(const Vector2& anchor)
{
	anchor_ = anchor;
}

void UIElement::SetAnchoredPosition(const Vector2& anchoredPosition)
{
	anchoredPosition_ = anchoredPosition;
}

Vector2 UIElement::GetAnchoredPosition() const
{
	return anchoredPosition_;
}

void UIElement::SetSize(const Vector2& size)
{
	size_ = size;
}

Vector2 UIElement::GetSize() const
{
	return size_;
}

void UIElement::SetPivot(const Vector2& pivot)
{
	pivot_ = pivot;
}

void UIElement::SetSortingOrder(int sortingOrder)
{
	sortingOrder_ = sortingOrder;
}

int UIElement::GetSortingOrder() const
{
	return sortingOrder_;
}

float UIElement::GetScale()
{
	int screenWidth = 0;
	int screenHeight = 0;
	GetDrawScreenSize(&screenWidth, &screenHeight);
	return screenHeight > 0 ? static_cast<float>(screenHeight) / REFERENCE_HEIGHT : 1.0f;
}

void UIElement::GetScreenRect(float& outLeft, float& outTop, float& outWidth, float& outHeight) const
{
	int screenWidth = 0;
	int screenHeight = 0;
	GetDrawScreenSize(&screenWidth, &screenHeight);
	const float scale = GetScale();

	// Unity と同じ「下が 0、上が +」で基準点の位置を出し、DxLib の「上が 0、下が +」に直す。
	// アンカーは画面の割合なのでそのまま、位置と大きさは基準解像度の単位なので拡大率を掛ける
	const float pivotX = anchor_.x * static_cast<float>(screenWidth) + anchoredPosition_.x * scale;
	const float pivotYFromBottom = anchor_.y * static_cast<float>(screenHeight) + anchoredPosition_.y * scale;
	const float pivotY = static_cast<float>(screenHeight) - pivotYFromBottom;

	outWidth = size_.x * scale;
	outHeight = size_.y * scale;
	outLeft = pivotX - pivot_.x * outWidth;
	outTop = pivotY - (1.0f - pivot_.y) * outHeight;
}
