#include "Game/Camera/ThirdPersonCamera.h"

#include <cmath>
#include <nlohmann/json.hpp>
#include "Engine/Core/Cursor.h"
#include "Engine/Core/EngineConfig.h"
#include "Engine/Core/Input.h"
#include "Engine/Core/Time.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Math/Quaternion.h"
#include "Engine/Rendering/Camera.h"
#include "Engine/Scene/Transform.h"
#include "Game/Common/GameInput.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#include "Engine/Debug/DebugManager.h"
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

	// カメラを奥の限界より手前へ寄せるときの、いちばん近い距離（m。プレイヤーに重ならないように）
	constexpr float MIN_DISTANCE = 2.5f;
}

ThirdPersonCamera::ThirdPersonCamera(Transform* target)
	: target_(target)
{
}

const char* ThirdPersonCamera::GetTypeName() const
{
	return "ThirdPersonCamera";
}

void ThirdPersonCamera::Awake()
{
	LoadParameters();
}

void ThirdPersonCamera::Start()
{
	// 最初から目標の位置にいる（始まった瞬間にカメラが滑ってくるのを見せない）
	focus_ = GetTargetFocus();
	focusVelocity_ = Vector3::ZERO;
	yaw_ = startYaw_;
}

void ThirdPersonCamera::LateUpdate()
{
	// 揺れは時間を止めて（ポーズ・ヒットストップ）いても止めない方が手応えが出るので、unscaled で進める
	const float deltaTime = Time::GetUnscaledDeltaTime();
	const float scaledDeltaTime = Time::GetDeltaTime();

	UpdateCursorLock();
	UpdateLook(deltaTime);

	// 横と縦で遅れを変えて追いかける
	const Vector3 targetFocus = GetTargetFocus();
	Vector3 horizontalVelocity(focusVelocity_.x, 0.0f, focusVelocity_.z);
	Vector3 verticalVelocity(0.0f, focusVelocity_.y, 0.0f);
	const Vector3 horizontal = Vector3::SmoothDamp(Vector3(focus_.x, 0.0f, focus_.z), Vector3(targetFocus.x, 0.0f, targetFocus.z), horizontalVelocity, smoothTime_, scaledDeltaTime);
	const Vector3 vertical = Vector3::SmoothDamp(Vector3(0.0f, focus_.y, 0.0f), Vector3(0.0f, targetFocus.y, 0.0f), verticalVelocity, verticalSmoothTime_, scaledDeltaTime);
	focus_ = Vector3(horizontal.x, vertical.y, horizontal.z);
	focusVelocity_ = Vector3(horizontalVelocity.x, verticalVelocity.y, horizontalVelocity.z);

	// 揺れ
	trauma_ = Mathf::Max(0.0f, trauma_ - traumaDecay_ * deltaTime);
	shakeTime_ += deltaTime * shakeFrequency_;
	const float shake = trauma_ * trauma_;
	const float pitch = pitch_ + maxShakeAngle_ * shake * SmoothNoise(shakeTime_, 1.0f);
	const float yaw = yaw_ + maxShakeAngle_ * shake * SmoothNoise(shakeTime_, 2.0f);
	const float roll = maxShakeAngle_ * shake * SmoothNoise(shakeTime_, 3.0f);
	const Vector3 offset = Vector3(SmoothNoise(shakeTime_, 4.0f), SmoothNoise(shakeTime_, 5.0f), 0.0f) * (maxShakeOffset_ * shake);

	const Quaternion rotation = Quaternion::Euler(pitch, yaw, roll);
	const Vector3 forward = rotation * Vector3::FORWARD;

	// 奥のテレビにめり込まないよう、限界を越えるなら距離を縮める
	float distance = distance_;
	if (forward.z < -0.001f)
	{
		const float limitDistance = (focus_.z - backLimitZ_) / forward.z;
		distance = Mathf::Clamp(Mathf::Min(distance, limitDistance), MIN_DISTANCE, distance_);
	}

	Transform* transform = GetTransform();
	transform->SetRotation(rotation);
	transform->SetPosition(focus_ - forward * distance + rotation * offset);

	if (Camera* camera = GetComponent<Camera>())
	{
		camera->SetFieldOfView(fieldOfView_);
	}
}

void ThirdPersonCamera::OnDestroy()
{
	// タイトルへ戻るときなど、カーソルを固定したまま残さない
	if (hasLockedCursor_)
	{
		Cursor::SetLockState(CURSOR_LOCK_MODE::NONE);
		hasLockedCursor_ = false;
	}
}

void ThirdPersonCamera::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::Text("向き: 横 %.1f 度　縦 %.1f 度", yaw_, pitch_);
	ImGui::SliderFloat("始めの横の向き", &startYaw_, -180.0f, 180.0f);
	ImGui::SliderFloat("距離", &distance_, 3.0f, 25.0f);
	ImGui::SliderFloat("見下ろす角度", &pitch_, minPitch_, maxPitch_);
	ImGui::SliderFloat("見下ろす角度の下限", &minPitch_, -20.0f, 45.0f);
	ImGui::SliderFloat("見下ろす角度の上限", &maxPitch_, 30.0f, 89.0f);
	ImGui::SliderFloat("追いかける点の高さ(m)", &focusHeight_, 0.0f, 3.0f);
	ImGui::SliderFloat("横の遅れ(秒)", &smoothTime_, 0.0f, 1.0f);
	ImGui::SliderFloat("縦の遅れ(秒)", &verticalSmoothTime_, 0.0f, 1.0f);
	ImGui::SliderFloat("画角", &fieldOfView_, 30.0f, 90.0f);
	ImGui::SliderFloat("マウスの感度", &mouseSensitivity_, 0.01f, 0.5f);
	ImGui::SliderFloat("スティックの速さ", &stickSpeed_, 30.0f, 400.0f);
	ImGui::Checkbox("上下を反対にする", &isInvertY_);
	ImGui::SliderFloat("奥の限界(m)", &backLimitZ_, 5.0f, 30.0f);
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

bool ThirdPersonCamera::HasParameters() const
{
	return true;
}

void ThirdPersonCamera::ToJson(nlohmann::json& json) const
{
	json["startYaw"] = startYaw_;
	json["distance"] = distance_;
	json["pitch"] = pitch_;
	json["minPitch"] = minPitch_;
	json["maxPitch"] = maxPitch_;
	json["focusHeight"] = focusHeight_;
	json["smoothTime"] = smoothTime_;
	json["verticalSmoothTime"] = verticalSmoothTime_;
	json["fieldOfView"] = fieldOfView_;
	json["mouseSensitivity"] = mouseSensitivity_;
	json["stickSpeed"] = stickSpeed_;
	json["invertY"] = isInvertY_;
	json["backLimitZ"] = backLimitZ_;
	json["maxShakeAngle"] = maxShakeAngle_;
	json["maxShakeOffset"] = maxShakeOffset_;
	json["shakeFrequency"] = shakeFrequency_;
	json["traumaDecay"] = traumaDecay_;
}

void ThirdPersonCamera::FromJson(const nlohmann::json& json)
{
	startYaw_ = json.value("startYaw", startYaw_);
	distance_ = json.value("distance", distance_);
	pitch_ = json.value("pitch", pitch_);
	minPitch_ = json.value("minPitch", minPitch_);
	maxPitch_ = json.value("maxPitch", maxPitch_);
	focusHeight_ = json.value("focusHeight", focusHeight_);
	smoothTime_ = json.value("smoothTime", smoothTime_);
	verticalSmoothTime_ = json.value("verticalSmoothTime", verticalSmoothTime_);
	fieldOfView_ = json.value("fieldOfView", fieldOfView_);
	mouseSensitivity_ = json.value("mouseSensitivity", mouseSensitivity_);
	stickSpeed_ = json.value("stickSpeed", stickSpeed_);
	isInvertY_ = json.value("invertY", isInvertY_);
	backLimitZ_ = json.value("backLimitZ", backLimitZ_);
	maxShakeAngle_ = json.value("maxShakeAngle", maxShakeAngle_);
	maxShakeOffset_ = json.value("maxShakeOffset", maxShakeOffset_);
	shakeFrequency_ = json.value("shakeFrequency", shakeFrequency_);
	traumaDecay_ = json.value("traumaDecay", traumaDecay_);
}

void ThirdPersonCamera::AddTrauma(float amount)
{
	trauma_ = Mathf::Clamp01(trauma_ + amount);
}

void ThirdPersonCamera::UpdateLook(float deltaTime)
{
	// 操作できないとき（カウントダウン・ポーズ・終わった後）は回さない
	if (!GameInput::IsEnabled())
	{
		return;
	}
	const float invert = isInvertY_ ? -1.0f : 1.0f;
	if (Cursor::IsLocked())
	{
		// マウスを右へ動かすと右を向き、下へ動かすと見下ろす（画面の座標は下が +）
		const Vector2 mouse = Input::GetMouseDelta();
		yaw_ += mouse.x * mouseSensitivity_;
		pitch_ += mouse.y * mouseSensitivity_ * invert;
	}
	const Vector2 stick = GameInput::GetLook();
	yaw_ += stick.x * stickSpeed_ * deltaTime;
	pitch_ -= stick.y * stickSpeed_ * deltaTime * invert;

	pitch_ = Mathf::Clamp(pitch_, minPitch_, Mathf::Max(minPitch_, maxPitch_));
	// 横の向きは -180〜180 にまとめておく（数字が大きくなり続けないように）
	if (yaw_ > 180.0f)
	{
		yaw_ -= 360.0f;
	}
	else if (yaw_ < -180.0f)
	{
		yaw_ += 360.0f;
	}
}

void ThirdPersonCamera::UpdateCursorLock()
{
	// 遊んでいて、デバッグ画面を開いていないときだけ固定する
	// （ポーズ中・結果のメニュー・デバッグ画面ではマウスでボタンを押せるように出しておく）
	bool shouldLock = GameInput::IsEnabled();
#ifdef USE_DEBUG_TOOLS
	shouldLock = shouldLock && !DebugManager::IsVisible();
#endif
	if (shouldLock && !Cursor::IsLocked())
	{
		Cursor::SetLockState(CURSOR_LOCK_MODE::LOCKED);
		hasLockedCursor_ = true;
	}
	else if (!shouldLock && hasLockedCursor_ && Cursor::IsLocked())
	{
		Cursor::SetLockState(CURSOR_LOCK_MODE::NONE);
		hasLockedCursor_ = false;
	}
}

Vector3 ThirdPersonCamera::GetTargetFocus() const
{
	if (target_ == nullptr)
	{
		return Vector3::UP * focusHeight_;
	}
	return target_->GetPosition() + Vector3::UP * focusHeight_;
}
