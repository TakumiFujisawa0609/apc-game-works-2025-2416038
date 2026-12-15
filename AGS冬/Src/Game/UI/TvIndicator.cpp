#include "Game/UI/TvIndicator.h"

#include <cmath>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Core/Resources.h"
#include "Engine/Core/Screen.h"
#include "Engine/Core/Time.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Rendering/Camera.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Transform.h"
#include "Engine/UI/Image.h"
#include "Engine/UI/UIElement.h"
#include "Game/Stage/TvScreen.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

namespace
{
	/// <summary>
	/// 画面の真ん中を基準にした Image を作る
	/// </summary>
	/// <param name="scene">作るシーン</param>
	/// <param name="parent">親</param>
	/// <param name="name">名前</param>
	/// <param name="texturePath">画像</param>
	/// <param name="size">大きさ（基準解像度の単位）</param>
	/// <returns>Image</returns>
	Image* CreateCenteredImage(Scene& scene, Transform* parent, const char* name, const char* texturePath, float size)
	{
		GameObject* gameObject = scene.CreateGameObject(name);
		gameObject->GetTransform()->SetParent(parent, false);
		Image* image = gameObject->AddComponent<Image>(texturePath);
		image->SetAnchor(Vector2(0.5f, 0.5f));
		image->SetPivot(Vector2(0.5f, 0.5f));
		image->SetSize(Vector2(size, size));
		return image;
	}
}

TvIndicator* TvIndicator::Create(Scene& scene, Transform* parent, TvScreen* tv, Camera* camera)
{
	Image* arrow = CreateCenteredImage(scene, parent, "TV Arrow", ARROW_TEXTURE, ARROW_SIZE);
	Image* icon = CreateCenteredImage(scene, parent, "TV Icon", ICON_TEXTURE, ICON_SIZE);
	GameObject* owner = scene.CreateGameObject("TV Indicator");
	owner->GetTransform()->SetParent(parent, false);
	return owner->AddComponent<TvIndicator>(tv, camera, arrow, icon);
}

void TvIndicator::Preload()
{
	Resources::PreloadTexture(ARROW_TEXTURE);
	Resources::PreloadTexture(ICON_TEXTURE);
}

TvIndicator::TvIndicator(TvScreen* tv, Camera* camera, Image* arrow, Image* icon)
	: tv_(tv)
	, camera_(camera)
	, arrow_(arrow)
	, icon_(icon)
{
}

const char* TvIndicator::GetTypeName() const
{
	return "TvIndicator";
}

void TvIndicator::Start()
{
	// 始まる前に映したもの（ロゴなど）では出さない
	lastVersion_ = tv_ != nullptr ? tv_->GetContentVersion() : 0;
	SetVisible(false);
}

void TvIndicator::LateUpdate()
{
	if (tv_ == nullptr || camera_ == nullptr)
	{
		return;
	}
	const float deltaTime = Time::GetUnscaledDeltaTime();

	// 新しいお題が出たら、見るのを待ち始める
	const int version = tv_->GetContentVersion();
	if (version != lastVersion_)
	{
		lastVersion_ = version;
		watchTimer_ = WATCH_TIME;
		seenTimer_ = 0.0f;
	}
	if (watchTimer_ <= 0.0f)
	{
		SetVisible(false);
		return;
	}
	watchTimer_ -= deltaTime;

	Vector2 direction;
	if (FindDirection(direction))
	{
		// 画面に入っている：矢印はいらない。しばらく見えていたら、見たとみなして待つのをやめる
		SetVisible(false);
		seenTimer_ += deltaTime;
		if (seenTimer_ >= SEEN_TIME)
		{
			watchTimer_ = 0.0f;
		}
		return;
	}
	seenTimer_ = 0.0f;

	// 画面のふちの、テレビの方向の位置に置く（画面の四角に沿わせる）
	const float halfHeight = UIElement::REFERENCE_HEIGHT * 0.5f - EDGE_MARGIN;
	const float aspect = static_cast<float>(Screen::GetWidth()) / Mathf::Max(static_cast<float>(Screen::GetHeight()), 1.0f);
	const float halfWidth = UIElement::REFERENCE_HEIGHT * aspect * 0.5f - EDGE_MARGIN;
	const float scaleX = Mathf::Abs(direction.x) > 0.0001f ? halfWidth / Mathf::Abs(direction.x) : 1.0e6f;
	const float scaleY = Mathf::Abs(direction.y) > 0.0001f ? halfHeight / Mathf::Abs(direction.y) : 1.0e6f;
	const Vector2 position = direction * Mathf::Min(scaleX, scaleY);

	pulseTime_ += deltaTime;
	const float pulse = 1.0f + PULSE_SCALE * std::sin(pulseTime_ * PULSE_SPEED);
	arrow_->SetAnchoredPosition(position);
	arrow_->SetRotation(std::atan2(direction.y, direction.x) * Mathf::RAD2DEG);
	arrow_->SetSize(Vector2(ARROW_SIZE, ARROW_SIZE) * pulse);
	icon_->SetAnchoredPosition(position - direction * ICON_DISTANCE);
	SetVisible(true);
}

void TvIndicator::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::Text("待っている残り: %.1f 秒", Mathf::Max(watchTimer_, 0.0f));
	if (ImGui::Button("試しに出す"))
	{
		watchTimer_ = WATCH_TIME;
		seenTimer_ = 0.0f;
	}
#endif
}

void TvIndicator::SetVisible(bool isVisible)
{
	if (arrow_ != nullptr)
	{
		arrow_->SetEnabled(isVisible);
	}
	if (icon_ != nullptr)
	{
		icon_->SetEnabled(isVisible);
	}
}

bool TvIndicator::FindDirection(Vector2& outDirection) const
{
	// テレビの画面の中心を、カメラから見た座標（右が +X、上が +Y、前が +Z）にする
	const Vector3 local = camera_->GetTransform()->InverseTransformPoint(tv_->GetScreenCenter());
	const float aspect = static_cast<float>(Screen::GetWidth()) / Mathf::Max(static_cast<float>(Screen::GetHeight()), 1.0f);
	// 画角は縦の角度（DxLib の SetupCamera_Perspective と同じ）
	const float tanHalf = std::tan(camera_->GetFieldOfView() * Mathf::DEG2RAD * 0.5f);

	if (local.z > 0.1f)
	{
		// 前にある：画面のどこに映るかを出す（-1〜1）
		const float x = local.x / (local.z * tanHalf * aspect);
		const float y = local.y / (local.z * tanHalf);
		if (Mathf::Abs(x) <= ON_SCREEN_RATIO && Mathf::Abs(y) <= ON_SCREEN_RATIO)
		{
			return true;
		}
		outDirection = Vector2(x * aspect, y);
	}
	else
	{
		// 後ろにある：振り向く向き（左右）が大事なので、横のずれで左右を決め、下向きを混ぜる（真後ろなら真下を指す）
		outDirection = Vector2(local.x, -Mathf::Abs(local.z) * 0.6f);
	}
	outDirection = outDirection.Normalized();
	return false;
}
