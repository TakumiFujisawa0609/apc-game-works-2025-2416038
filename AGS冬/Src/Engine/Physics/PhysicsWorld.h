#pragma once

#include <vector>
#include "Engine/Physics/CollisionShape.h"
#include "Engine/Physics/RaycastHit.h"
#include "Engine/Spatial/DynamicAabbTree.h"

class Collider;

// 1 フレームの物理の問い合わせの数（デバッグ表示用）
struct PhysicsStats
{
	int queryCount = 0;			// 広域判定の問い合わせの回数
	int candidateCount = 0;		// 広域判定が返した候補の数（＝詳細判定を行った数）
	int bruteForceCount = 0;	// 総当たりだったら詳細判定した数（問い合わせ × コライダの数）
	int triggerPairCount = 0;	// 重なっているトリガーの組の数
};

// 物理の世界（シーンごとに 1 つ。Unity の PhysicsScene 相当）
// 当たり判定を 2 段階で行う：
//   1. 広域判定（ブロードフェーズ）：DynamicAabbTree で「箱が重なる物」だけに絞る
//   2. 詳細判定（ナローフェーズ）：絞った物だけを本当の形（Narrowphase）で調べる
// コライダの登録、レイキャストなどの問い合わせ、トリガーの出入りの通知をまとめて受け持つ。
class PhysicsWorld
{
public:
	// 広域判定の箱を太らせる量（これ以内の動きなら木を組み直さない）
	static constexpr float PROXY_MARGIN = 0.1f;

	// SphereCast で当たりを詰めるときの二分探索の回数
	static constexpr int SPHERE_CAST_REFINE_ITERATIONS = 8;

	// SphereCast の 1 歩の最小距離
	static constexpr float SPHERE_CAST_MIN_STEP = 0.02f;

	PhysicsWorld();
	~PhysicsWorld();

	PhysicsWorld(const PhysicsWorld&) = delete;
	PhysicsWorld& operator=(const PhysicsWorld&) = delete;

	/// <summary>
	/// コライダを登録する（Collider::OnEnable から呼ばれる）
	/// </summary>
	/// <param name="collider">コライダ</param>
	void AddCollider(Collider* collider);

	/// <summary>
	/// コライダの登録を外す（Collider::OnDisable から呼ばれる。重なっていたトリガーの記録も消す）
	/// </summary>
	/// <param name="collider">コライダ</param>
	void RemoveCollider(Collider* collider);

	/// <summary>
	/// 登録されているか
	/// </summary>
	/// <param name="collider">コライダ</param>
	/// <returns>登録されていれば true</returns>
	bool Contains(const Collider* collider) const;

	/// <summary>
	/// 1 つのコライダの位置を広域判定に反映する（自分で動く CharacterController が呼ぶ）
	/// </summary>
	/// <param name="collider">コライダ</param>
	void UpdateCollider(Collider* collider);

	/// <summary>
	/// 全コライダの位置を広域判定に反映する（Unity の Physics.SyncTransforms。毎フレーム更新の前に呼ぶ）
	/// </summary>
	void SyncTransforms();

	/// <summary>
	/// 動くコライダとトリガーの重なりを調べ、入った / 出たを通知する（毎フレーム Update の後に呼ぶ）
	/// </summary>
	void UpdateTriggers();

	/// <summary>
	/// 箱と重なるコライダを集める（広域判定だけ。詳細判定は呼び出し側で行う）
	/// </summary>
	/// <param name="bounds">箱</param>
	/// <param name="outColliders">見つかったコライダ（前の中身は消す）</param>
	void QueryBounds(const Bounds& bounds, std::vector<Collider*>& outColliders);

	/// <summary>
	/// レイを飛ばして一番近いコライダを探す（トリガーは無視）
	/// </summary>
	/// <param name="origin">始点</param>
	/// <param name="direction">向き（長さ 1）</param>
	/// <param name="maxDistance">最大距離</param>
	/// <param name="layerMask">対象にするレイヤーのマスク</param>
	/// <param name="outHit">当たった情報</param>
	/// <returns>当たれば true</returns>
	bool Raycast(const Vector3& origin, const Vector3& direction, float maxDistance, unsigned int layerMask, RaycastHit& outHit);

	/// <summary>
	/// 球を飛ばして一番近いコライダを探す（トリガーは無視）
	/// </summary>
	/// <param name="origin">始点（球の中心）</param>
	/// <param name="radius">球の半径</param>
	/// <param name="direction">向き（長さ 1）</param>
	/// <param name="maxDistance">最大距離</param>
	/// <param name="layerMask">対象にするレイヤーのマスク</param>
	/// <param name="outHit">当たった情報（distance は球の中心が進めた距離）</param>
	/// <returns>当たれば true</returns>
	bool SphereCast(const Vector3& origin, float radius, const Vector3& direction, float maxDistance, unsigned int layerMask, RaycastHit& outHit);

	/// <summary>
	/// 形と重なっているコライダを集める
	/// </summary>
	/// <param name="shape">形</param>
	/// <param name="layerMask">対象にするレイヤーのマスク</param>
	/// <param name="includeTriggers">トリガーも含めるか</param>
	/// <returns>重なっているコライダ</returns>
	std::vector<Collider*> OverlapShape(const CollisionShape& shape, unsigned int layerMask, bool includeTriggers);

	/// <summary>
	/// 登録されているコライダの一覧
	/// </summary>
	/// <returns>登録されているコライダの一覧</returns>
	const std::vector<Collider*>& GetColliders() const;

	/// <summary>
	/// 広域判定の木（デバッグ表示用）
	/// </summary>
	/// <returns>広域判定の木</returns>
	const DynamicAabbTree& GetTree() const;

	/// <summary>
	/// このフレームの問い合わせの数
	/// </summary>
	/// <returns>問い合わせの数</returns>
	const PhysicsStats& GetStats() const;

	/// <summary>
	/// 問い合わせの数を 0 に戻す（フレームの最初に呼ぶ）
	/// </summary>
	void ResetStats();

private:
	// 重なっているトリガーの組（a < b になるよう並べて持つ）
	struct TriggerPair
	{
		Collider* a = nullptr;	// コライダ 1
		Collider* b = nullptr;	// コライダ 2
	};

	/// <summary>
	/// 球がどれかのコライダにめり込んでいるかを調べる（一番深いもの）
	/// </summary>
	/// <param name="candidates">調べるコライダ（広域判定で絞ったもの）</param>
	/// <param name="center">球の中心</param>
	/// <param name="radius">球の半径</param>
	/// <param name="outHit">めり込んだ情報</param>
	/// <returns>めり込んでいれば true</returns>
	static bool CheckSphere(const std::vector<Collider*>& candidates, const Vector3& center, float radius, RaycastHit& outHit);

	/// <summary>
	/// 問い合わせの対象にするか（トリガーとレイヤーで絞る）
	/// </summary>
	/// <param name="collider">コライダ</param>
	/// <param name="layerMask">対象にするレイヤーのマスク</param>
	/// <param name="includeTriggers">トリガーも含めるか</param>
	/// <returns>対象にするなら true</returns>
	static bool IsTarget(const Collider* collider, unsigned int layerMask, bool includeTriggers);

	/// <summary>
	/// 組が記録にあるか
	/// </summary>
	/// <param name="pairs">記録</param>
	/// <param name="pair">組</param>
	/// <returns>あれば true</returns>
	static bool ContainsPair(const std::vector<TriggerPair>& pairs, const TriggerPair& pair);

	DynamicAabbTree tree_;
	std::vector<Collider*> colliders_;
	std::vector<TriggerPair> triggerPairs_;
	std::vector<Collider*> queryBuffer_;
	PhysicsStats stats_;
};
