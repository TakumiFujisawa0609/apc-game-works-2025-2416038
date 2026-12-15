#pragma once

#include <vector>
#include "Engine/Math/Quaternion.h"
#include "Engine/Math/Vector3.h"
#include "Engine/Scene/Component.h"

// 位置・回転・スケールと親子関係（Unity の Transform 相当）
class Transform : public Component
{
public:
	Transform();
	~Transform() override;

	const char* GetTypeName() const override;
	void OnInspectorGUI() override;

	/// <summary>
	/// ワールド座標
	/// </summary>
	/// <returns>ワールド座標</returns>
	Vector3 GetPosition() const;

	/// <summary>
	/// ワールド座標を設定する
	/// </summary>
	/// <param name="position">ワールド座標</param>
	void SetPosition(const Vector3& position);

	/// <summary>
	/// 親から見た座標
	/// </summary>
	/// <returns>親から見た座標</returns>
	Vector3 GetLocalPosition() const;

	/// <summary>
	/// 親から見た座標を設定する
	/// </summary>
	/// <param name="localPosition">親から見た座標</param>
	void SetLocalPosition(const Vector3& localPosition);

	/// <summary>
	/// ワールドの回転
	/// </summary>
	/// <returns>ワールドの回転</returns>
	Quaternion GetRotation() const;

	/// <summary>
	/// ワールドの回転を設定する
	/// </summary>
	/// <param name="rotation">ワールドの回転</param>
	void SetRotation(const Quaternion& rotation);

	/// <summary>
	/// 親から見た回転
	/// </summary>
	/// <returns>親から見た回転</returns>
	Quaternion GetLocalRotation() const;

	/// <summary>
	/// 親から見た回転を設定する
	/// </summary>
	/// <param name="localRotation">親から見た回転</param>
	void SetLocalRotation(const Quaternion& localRotation);

	/// <summary>
	/// ワールドの回転をオイラー角（度）で返す
	/// </summary>
	/// <returns>オイラー角（度）</returns>
	Vector3 GetEulerAngles() const;

	/// <summary>
	/// ワールドの回転をオイラー角（度）で設定する
	/// </summary>
	/// <param name="eulerAngles">オイラー角</param>
	void SetEulerAngles(const Vector3& eulerAngles);

	/// <summary>
	/// 親から見たスケール
	/// </summary>
	/// <returns>親から見たスケール</returns>
	Vector3 GetLocalScale() const;

	/// <summary>
	/// 親から見たスケールを設定する
	/// </summary>
	/// <param name="localScale">スケール</param>
	void SetLocalScale(const Vector3& localScale);

	/// <summary>
	/// ワールドでのおおよそのスケール（親のスケールを掛けたもの）
	/// </summary>
	/// <returns>ワールドでのおおよそのスケール（親のスケールを掛けたもの）</returns>
	Vector3 GetLossyScale() const;

	/// <summary>
	/// 前方向（ローカルの +Z）
	/// </summary>
	/// <returns>前方向（ローカルの +Z）</returns>
	Vector3 GetForward() const;

	/// <summary>
	/// 右方向（ローカルの +X）
	/// </summary>
	/// <returns>右方向（ローカルの +X）</returns>
	Vector3 GetRight() const;

	/// <summary>
	/// 上方向（ローカルの +Y）
	/// </summary>
	/// <returns>上方向（ローカルの +Y）</returns>
	Vector3 GetUp() const;

	/// <summary>
	/// target の方を向く
	/// </summary>
	/// <param name="target">見る位置</param>
	/// <param name="up">上方向の目安</param>
	void LookAt(const Vector3& target, const Vector3& up = Vector3::UP);

	/// <summary>
	/// ワールド座標で移動する
	/// </summary>
	/// <param name="translation">移動量</param>
	void Translate(const Vector3& translation);

	/// <summary>
	/// 自分の軸で回転する
	/// </summary>
	/// <param name="eulerAngles">回転量（度）</param>
	void Rotate(const Vector3& eulerAngles);

	/// <summary>
	/// ローカル座標の点をワールド座標にする
	/// </summary>
	/// <param name="point">ローカル座標</param>
	/// <returns>ワールド座標の点</returns>
	Vector3 TransformPoint(const Vector3& point) const;

	/// <summary>
	/// ワールド座標の点をローカル座標にする
	/// </summary>
	/// <param name="point">ワールド座標</param>
	/// <returns>ローカル座標の点</returns>
	Vector3 InverseTransformPoint(const Vector3& point) const;

	/// <summary>
	/// ローカルの向きをワールドの向きにする（スケールは無視）
	/// </summary>
	/// <param name="direction">ローカルの向き</param>
	/// <returns>ワールドの向き</returns>
	Vector3 TransformDirection(const Vector3& direction) const;

	/// <summary>
	/// ワールドの向きをローカルの向きにする（スケールは無視）
	/// </summary>
	/// <param name="direction">ワールドの向き</param>
	/// <returns>ローカルの向き</returns>
	Vector3 InverseTransformDirection(const Vector3& direction) const;

	/// <summary>
	/// 親
	/// </summary>
	/// <returns>親</returns>
	Transform* GetParent() const;

	/// <summary>
	/// 親を設定する
	/// </summary>
	/// <param name="parent">新しい親（nullptr で親なし）</param>
	/// <param name="worldPositionStays">ワールドでの位置・回転を保つか</param>
	void SetParent(Transform* parent, bool worldPositionStays = true);

	/// <summary>
	/// 子の一覧
	/// </summary>
	/// <returns>子の一覧</returns>
	const std::vector<Transform*>& GetChildren() const;

	/// <summary>
	/// 親子関係を切る（Scene が破棄の直前に呼ぶ）
	/// </summary>
	void DetachFromHierarchy();

private:
	/// <summary>
	/// 子の一覧から外す
	/// </summary>
	/// <param name="child">外す子</param>
	void RemoveChild(Transform* child);

	Vector3 localPosition_;
	Quaternion localRotation_;
	Vector3 localScale_ = Vector3(1.0f, 1.0f, 1.0f);
	Transform* parent_ = nullptr;
	std::vector<Transform*> children_;
};
