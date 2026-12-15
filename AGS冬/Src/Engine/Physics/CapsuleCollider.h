#pragma once

#include "Engine/Physics/Collider.h"

// カプセルのコライダ（ローカルの Y 軸向き。Unity の CapsuleCollider 相当）
class CapsuleCollider : public Collider
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="radius">半径（ローカル）</param>
	/// <param name="height">両端の球を含めた高さ（ローカル）</param>
	CapsuleCollider(float radius = 0.5f, float height = 2.0f);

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
	/// 高さ（ローカル）
	/// </summary>
	/// <returns>高さ（ローカル）</returns>
	float GetHeight() const;

	/// <summary>
	/// 高さ（ローカル）を設定する
	/// </summary>
	/// <param name="height">高さ</param>
	void SetHeight(float height);

	/// <summary>
	/// スケールを掛けたワールドの線分と半径を求める
	/// </summary>
	/// <param name="outStart">線分の下端</param>
	/// <param name="outEnd">線分の上端</param>
	/// <param name="outRadius">半径</param>
	void GetWorldCapsule(Vector3& outStart, Vector3& outEnd, float& outRadius) const;

private:
	float radius_ = 0.5f;
	float height_ = 2.0f;
};
