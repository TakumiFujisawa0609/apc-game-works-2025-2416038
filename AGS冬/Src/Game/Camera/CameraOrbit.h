#pragma once

#include "Engine/Math/Vector3.h"
#include "Engine/Scene/Component.h"

// ある点の周りをゆっくり回りながら見るカメラの動き（タイトルやリザルトの背景用）
class CameraOrbit : public Component
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="center">見る点</param>
	/// <param name="radius">回る半径</param>
	/// <param name="height">見る点からの高さ</param>
	/// <param name="speed">回る速さ（度 / 秒）</param>
	CameraOrbit(const Vector3& center, float radius, float height, float speed);

	const char* GetTypeName() const override;
	void Start() override;
	void LateUpdate() override;
	void OnInspectorGUI() override;

private:
	/// <summary>
	/// 今の角度から位置と向きを決める
	/// </summary>
	void Apply();

	Vector3 center_;
	float radius_ = 8.0f;
	float height_ = 3.0f;
	float speed_ = 10.0f;
	float angle_ = 0.0f;
};
