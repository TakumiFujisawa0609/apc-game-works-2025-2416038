#pragma once

#include "Engine/Physics/Collider.h"

// 箱のコライダ（回転・スケール対応。Unity の BoxCollider 相当）
class BoxCollider : public Collider
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="size">箱の大きさ（ローカル。Transform のスケールが掛かる）</param>
	explicit BoxCollider(const Vector3& size = Vector3(1.0f, 1.0f, 1.0f));

	const char* GetTypeName() const override;
	void OnInspectorGUI() override;

	CollisionShape GetWorldShape() const override;
	void DrawGizmo(const Color& color) const override;

	/// <summary>
	/// 箱の大きさ（ローカル）
	/// </summary>
	/// <returns>箱の大きさ（ローカル）</returns>
	Vector3 GetSize() const;

	/// <summary>
	/// 箱の大きさ（ローカル）を設定する
	/// </summary>
	/// <param name="size">大きさ</param>
	void SetSize(const Vector3& size);

	/// <summary>
	/// スケールを掛けた、各軸の半分の大きさ
	/// </summary>
	/// <returns>スケールを掛けた、各軸の半分の大きさ</returns>
	Vector3 GetWorldHalfExtents() const;

private:
	Vector3 size_;
};
