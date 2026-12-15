#pragma once

#include "Engine/Physics/Collider.h"

// 球のコライダ（Unity の SphereCollider 相当）
class SphereCollider : public Collider
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="radius">半径（ローカル。Transform のスケールの最大値が掛かる）</param>
	explicit SphereCollider(float radius = 0.5f);

	const char* GetTypeName() const override;
	void OnInspectorGUI() override;

	CollisionShape GetWorldShape() const override;
	void DrawGizmo(const Color& color) const override;

	/// <summary>
	/// 半径（ローカル）
	/// </summary>
	/// <returns>半径（ローカル）</returns>
	float GetRadius() const;

	/// <summary>
	/// 半径（ローカル）を設定する
	/// </summary>
	/// <param name="radius">半径</param>
	void SetRadius(float radius);

	/// <summary>
	/// スケールを掛けた半径
	/// </summary>
	/// <returns>スケールを掛けた半径</returns>
	float GetWorldRadius() const;

private:
	float radius_ = 0.5f;
};
