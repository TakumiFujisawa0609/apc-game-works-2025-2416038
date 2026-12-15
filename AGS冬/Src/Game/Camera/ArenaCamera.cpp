#include "Game/Camera/ArenaCamera.h"

#include <cmath>
#include <nlohmann/json.hpp>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Core/Time.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Math/Quaternion.h"
#include "Engine/Rendering/Camera.h"
#include "Engine/Scene/Transform.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

namespace
{
	/// <summary>
	/// なめらかなゆらぎ（-1〜1）。周波数の違う sin を重ねて、規則的に見えないようにする
	/// （パーリンノイズの代わり。カメラの揺れくらいならこれで十分）
	/// </summary>
	/// <param name="time">時間</param>
	/// <param name="seed">軸ごとにずらす値</param>
	/// <returns>ゆらぎ</returns>
	float SmoothNoise(float time, float seed)
	{
		return (std::sin(time * 1.00f + seed * 12.9f) * 0.5f
			+ std::sin(time * 2.31f + seed * 78.2f) * 0.3f
			+ std::sin(time * 4.73f + seed * 37.7f) * 0.2f);
	}
}

ArenaCamera::ArenaCamera(Transform* target, const Vector3& center)
	: target_(target)
	, center_(center)
{
}

const char* ArenaCamera::GetTypeName() const
{
	return "ArenaCamera";
}

void ArenaCamera::Awake()
{
	LoadParameters();
}

void ArenaCamera::Start()
{
	// 最初から目標の位置にいる（始まった瞬間にカメラが滑ってくるのを見せない）
	focus_ = GetFocusPoint();
	focusVelocity_ = Vector3::ZERO;
}

void ArenaCamera::LateUpdate()
{
	// 揺れは時間を止めて（ポーズ・ヒットストップ）いても止めない方が手応えが出るので、unscaled で進める
	const float deltaTime = Time::GetUnscaledDeltaTime();
	const float scaledDeltaTime = Time::GetDeltaTime();

	focus_ = Vector3::SmoothDamp(focus_, GetFocusPoint(), focusVelocity_, smoothTime_, scaledDeltaTime);

	// 揺れ
	trauma_ = Mathf::Max(0.0f, trauma_ - traumaDecay_ * deltaTime);
	shakeTime_ += deltaTime * shakeFrequency_;
	const float shake = trauma_ * trauma_;
	const float pitch = pitch_ + maxShakeAngle_ * shake * SmoothNoise(shakeTime_, 1.0f);
	const float yaw = maxShakeAngle_ * shake * SmoothNoise(shakeTime_, 2.0f);
	const float roll = maxShakeAngle_ * shake * SmoothNoise(shakeTime_, 3.0f);
	const Vector3 offset = Vector3(SmoothNoise(shakeTime_, 4.0f), SmoothNoise(shakeTime_, 5.0f), 0.0f) * (maxShakeOffset_ * shake);

	const Quaternion rotation = Quaternion::Euler(pitch, yaw, roll);
	Transform* transform = GetTransform();
	transform->SetRotation(rotation);
	transform->SetPosition(focus_ - rotation * Vector3::FORWARD * distance_ + rotation * offset);

	if (Camera* camera = GetComponent<Camera>())
	{
		camera->SetFieldOfView(fieldOfView_);
	}
}

void ArenaCamera::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::SliderFloat("距離", &distance_, 5.0f, 60.0f);
	ImGui::SliderFloat("見下ろす角度", &pitch_, 10.0f, 89.0f);
	ImGui::SliderFloat("奥へずらす量(m)", &lookAhead_, -10.0f, 10.0f);
	ImGui::SliderFloat("画角", &fieldOfView_, 20.0f, 90.0f);
	ImGui::SliderFloat("プレイヤーに寄せる割合", &followWeight_, 0.0f, 1.0f);
	ImGui::SliderFloat("寄せる遅れ(秒)", &smoothTime_, 0.0f, 2.0f);
	ImGui::Separator();
	ImGui::Text("トラウマ: %.2f", trauma_);
	ImGui::SliderFloat("揺れの角度(度)", &maxShakeAngle_, 0.0f, 15.0f);
	ImGui::SliderFloat("揺れのずれ(m)", &maxShakeOffset_, 0.0f, 2.0f);
	ImGui::SliderFloat("揺れの速さ", &shakeFrequency_, 1.0f, 60.0f);
	ImGui::SliderFloat("トラウマが減る速さ", &traumaDecay_, 0.1f, 5.0f);
	if (ImGui::Button("揺らす (0.4)"))
	{
		AddTrauma(0.4f);
	}
	ImGui::SameLine();
	if (ImGui::Button("揺らす (1.0)"))
	{
		AddTrauma(1.0f);
	}
#endif
}

bool ArenaCamera::HasParameters() const
{
	return true;
}

void ArenaCamera::ToJson(nlohmann::json& json) const
{
	json["distance"] = distance_;
	json["pitch"] = pitch_;
	json["lookAhead"] = lookAhead_;
	json["fieldOfView"] = fieldOfView_;
	json["followWeight"] = followWeight_;
	json["smoothTime"] = smoothTime_;
	json["maxShakeAngle"] = maxShakeAngle_;
	json["maxShakeOffset"] = maxShakeOffset_;
	json["shakeFrequency"] = shakeFrequency_;
	json["traumaDecay"] = traumaDecay_;
}

void ArenaCamera::FromJson(const nlohmann::json& json)
{
	distance_ = json.value("distance", distance_);
	pitch_ = json.value("pitch", pitch_);
	lookAhead_ = json.value("lookAhead", lookAhead_);
	fieldOfView_ = json.value("fieldOfView", fieldOfView_);
	followWeight_ = json.value("followWeight", followWeight_);
	smoothTime_ = json.value("smoothTime", smoothTime_);
	maxShakeAngle_ = json.value("maxShakeAngle", maxShakeAngle_);
	maxShakeOffset_ = json.value("maxShakeOffset", maxShakeOffset_);
	shakeFrequency_ = json.value("shakeFrequency", shakeFrequency_);
	traumaDecay_ = json.value("traumaDecay", traumaDecay_);
}

void ArenaCamera::AddTrauma(float amount)
{
	trauma_ = Mathf::Clamp01(trauma_ + amount);
}

Vector3 ArenaCamera::GetFocusPoint() const
{
	if (target_ == nullptr)
	{
		return center_ + Vector3(0.0f, 0.0f, lookAhead_);
	}
	// 高さは追わない（ジャンプのたびに画面が上下すると、床の位置が読みにくくなる）
	Vector3 targetPosition = target_->GetPosition();
	targetPosition.y = center_.y;
	return Vector3::Lerp(center_, targetPosition, followWeight_) + Vector3(0.0f, 0.0f, lookAhead_);
}
