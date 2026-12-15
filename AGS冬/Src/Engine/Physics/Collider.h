#pragma once

#include "Engine/Math/Bounds.h"
#include "Engine/Math/Color.h"
#include "Engine/Math/Vector3.h"
#include "Engine/Physics/CollisionShape.h"
#include "Engine/Scene/Component.h"

class PhysicsWorld;

// コライダの基底クラス（Unity の Collider 相当）
// 有効な間だけ、所属するシーンの PhysicsWorld に登録される。
// コライダは「どんな形か（GetWorldShape）」を答えるだけで、当たり判定の計算は PhysicsWorld と Narrowphase が行う。
class Collider : public Component
{
public:
	Collider();
	~Collider() override;

	void OnEnable() override;
	void OnDisable() override;
	void OnInspectorGUI() override;

	/// <summary>
	/// ワールド座標での形を求める
	/// </summary>
	/// <returns>形</returns>
	virtual CollisionShape GetWorldShape() const = 0;

	/// <summary>
	/// 形をワイヤーで描く（デバッグ表示用）
	/// </summary>
	/// <param name="color">線の色</param>
	virtual void DrawGizmo(const Color& color) const = 0;

	/// <summary>
	/// 動かない物か（動く物は CharacterController だけ。トリガーの出入りは、動く物が関わる組だけ調べる）
	/// </summary>
	/// <returns>動かない物なら true</returns>
	virtual bool IsStatic() const;

	/// <summary>
	/// 形を囲む軸に平行な箱（広域判定に入れる箱）
	/// </summary>
	/// <returns>形を囲む箱</returns>
	Bounds GetBounds() const;

	/// <summary>
	/// トリガー（押し出さず、出入りの通知だけ）か
	/// </summary>
	/// <returns>トリガー（押し出さず、出入りの通知だけ）なら true</returns>
	bool IsTrigger() const;

	/// <summary>
	/// トリガーにするか設定する
	/// </summary>
	/// <param name="isTrigger">トリガーにするか</param>
	void SetTrigger(bool isTrigger);

	/// <summary>
	/// 中心のずれ（ローカル）
	/// </summary>
	/// <returns>中心のずれ（ローカル）</returns>
	Vector3 GetCenter() const;

	/// <summary>
	/// 中心のずれ（ローカル）を設定する
	/// </summary>
	/// <param name="center">中心のずれ</param>
	void SetCenter(const Vector3& center);

	/// <summary>
	/// 中心のワールド座標
	/// </summary>
	/// <returns>中心のワールド座標</returns>
	Vector3 GetWorldCenter() const;

	/// <summary>
	/// 付いている GameObject のレイヤー
	/// </summary>
	/// <returns>付いている GameObject のレイヤー</returns>
	int GetLayer() const;

protected:
	/// <summary>
	/// 所属するシーンの物理の世界
	/// </summary>
	/// <returns>物理の世界（シーンが無ければ nullptr）</returns>
	PhysicsWorld* GetWorld() const;

	bool isTrigger_ = false;
	Vector3 center_;

private:
	// 広域判定の木での番号は PhysicsWorld だけが書き換える
	friend class PhysicsWorld;

	int proxyId_ = -1;
};
