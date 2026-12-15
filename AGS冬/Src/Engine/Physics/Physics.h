#pragma once

#include <vector>
#include "Engine/Math/Mathf.h"
#include "Engine/Math/Vector3.h"
#include "Engine/Physics/CollisionLayer.h"
#include "Engine/Physics/RaycastHit.h"

class Collider;
class PhysicsWorld;

// デバッグ表示用に記録したレイ / 球のキャスト
struct PhysicsCastRecord
{
	Vector3 origin;			// 始点
	Vector3 end;			// 終点（当たったら当たった位置）
	Vector3 hitNormal;		// 当たった面の法線
	float radius = 0.0f;	// 球の半径（レイなら 0）
	bool isHit = false;		// 当たったか
};

// 物理の窓口（Unity の Physics 相当）
// 重力の設定と、今のシーンの PhysicsWorld への問い合わせ（レイキャストなど）を受け持つ。
// 当たり判定の中身（広域判定・詳細判定・トリガー）は PhysicsWorld にある。
class Physics
{
public:
	/// <summary>
	/// 重力加速度
	/// </summary>
	/// <returns>重力加速度</returns>
	static Vector3 GetGravity();

	/// <summary>
	/// 重力加速度を設定する
	/// </summary>
	/// <param name="gravity">重力加速度</param>
	static void SetGravity(const Vector3& gravity);

	/// <summary>
	/// レイを飛ばして一番近いコライダを探す（トリガーは無視）
	/// </summary>
	/// <param name="origin">始点</param>
	/// <param name="direction">向き（正規化しなくてよい）</param>
	/// <param name="outHit">当たった情報</param>
	/// <param name="maxDistance">最大距離</param>
	/// <param name="layerMask">対象にするレイヤーのマスク</param>
	/// <returns>当たったか</returns>
	static bool Raycast(const Vector3& origin, const Vector3& direction, RaycastHit& outHit,
		float maxDistance = Mathf::INFINITY_VALUE, unsigned int layerMask = CollisionLayer::ALL);

	/// <summary>
	/// 球を飛ばして一番近いコライダを探す（トリガーは無視）
	/// </summary>
	/// <param name="origin">始点（球の中心）</param>
	/// <param name="radius">球の半径</param>
	/// <param name="direction">向き（正規化しなくてよい）</param>
	/// <param name="outHit">当たった情報（distance は球の中心が進めた距離）</param>
	/// <param name="maxDistance">最大距離</param>
	/// <param name="layerMask">対象にするレイヤーのマスク</param>
	/// <returns>当たったか</returns>
	static bool SphereCast(const Vector3& origin, float radius, const Vector3& direction, RaycastHit& outHit,
		float maxDistance, unsigned int layerMask = CollisionLayer::ALL);

	/// <summary>
	/// カプセルと重なっているコライダを集める
	/// </summary>
	/// <param name="start">線分の始点</param>
	/// <param name="end">線分の終点</param>
	/// <param name="radius">半径</param>
	/// <param name="layerMask">対象にするレイヤーのマスク</param>
	/// <param name="includeTriggers">トリガーも含めるか</param>
	/// <returns>重なっているコライダ</returns>
	static std::vector<Collider*> OverlapCapsule(const Vector3& start, const Vector3& end, float radius,
		unsigned int layerMask = CollisionLayer::ALL, bool includeTriggers = false);

	/// <summary>
	/// 登録されている（有効な）コライダの一覧（今のシーン）
	/// </summary>
	/// <returns>登録されている（有効な）コライダの一覧</returns>
	static const std::vector<Collider*>& GetColliders();

	/// <summary>
	/// 今のシーンの物理の世界
	/// </summary>
	/// <returns>物理の世界（シーンが無ければ nullptr）</returns>
	static PhysicsWorld* GetWorld();

	/// <summary>
	/// デバッグ表示用に記録したキャストの一覧
	/// </summary>
	/// <returns>デバッグ表示用に記録したキャストの一覧</returns>
	static const std::vector<PhysicsCastRecord>& GetCastRecords();

	/// <summary>
	/// デバッグ表示用の記録を消す（ゲームを 1 フレーム進める前に呼ぶ）
	/// </summary>
	static void ClearCastRecords();

private:
	/// <summary>
	/// デバッグ表示用に記録する（USE_DEBUG_TOOLS が無効なら何もしない）
	/// </summary>
	/// <param name="record">記録</param>
	static void RecordCast(const PhysicsCastRecord& record);

	// 記録の上限（多すぎると描画が重くなる）
	static constexpr size_t MAX_CAST_RECORDS = 256;

	static Vector3 gravity_;
	static std::vector<PhysicsCastRecord> castRecords_;
};
