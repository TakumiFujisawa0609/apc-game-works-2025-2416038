#pragma once

#include <vector>
#include "Engine/Physics/Collider.h"

// カプセルで押し出しながら動くキャラクター用のコライダ（Unity の CharacterController 相当）
// Transform の位置を足元として、center_ だけずらした位置にカプセルを置く。スケールは無視する。
class CharacterController : public Collider
{
public:
	// デバッグ表示用の接触の記録
	struct Contact
	{
		Vector3 point;	// 接触点
		Vector3 normal;	// 押し出された向き
	};

	CharacterController();

	const char* GetTypeName() const override;
	void OnInspectorGUI() override;

	CollisionShape GetWorldShape() const override;
	void DrawGizmo(const Color& color) const override;
	bool IsStatic() const override;

	/// <summary>
	/// 押し出しながら移動する
	/// </summary>
	/// <param name="motion">移動量（このフレームで動かしたい距離。速度 × deltaTime）</param>
	/// <returns>ぶつかった場所（CollisionFlags の組み合わせ）</returns>
	unsigned int Move(const Vector3& motion);

	/// <summary>
	/// 位置を直接変える（リスポーンなど。接地状態などはリセットする）
	/// </summary>
	/// <param name="position">新しい足元の位置</param>
	void Teleport(const Vector3& position);

	/// <summary>
	/// 最後の Move で接地していたか
	/// </summary>
	/// <returns>最後の Move で接地していたなら true</returns>
	bool IsGrounded() const;

	/// <summary>
	/// 最後の Move でぶつかった場所
	/// </summary>
	/// <returns>最後の Move でぶつかった場所</returns>
	unsigned int GetCollisionFlags() const;

	/// <summary>
	/// 最後の Move で実際に動いた速度
	/// </summary>
	/// <returns>最後の Move で実際に動いた速度</returns>
	Vector3 GetVelocity() const;

	/// <summary>
	/// 最後に接地した地面の法線
	/// </summary>
	/// <returns>最後に接地した地面の法線</returns>
	Vector3 GetGroundNormal() const;

	/// <summary>
	/// 最後の Move での接触の一覧（デバッグ表示用）
	/// </summary>
	/// <returns>最後の Move での接触の一覧（デバッグ表示用）</returns>
	const std::vector<Contact>& GetContacts() const;

	/// <summary>
	/// 半径
	/// </summary>
	/// <returns>半径</returns>
	float GetRadius() const;

	/// <summary>
	/// 半径を設定する
	/// </summary>
	/// <param name="radius">半径</param>
	void SetRadius(float radius);

	/// <summary>
	/// 高さ（両端の球を含む）
	/// </summary>
	/// <returns>高さ（両端の球を含む）</returns>
	float GetHeight() const;

	/// <summary>
	/// 高さを設定する（カプセルの中心も高さの半分に合わせ、足元が Transform の位置にくるようにする）
	/// </summary>
	/// <param name="height">高さ</param>
	void SetHeight(float height);

	/// <summary>
	/// 登れる坂の最大角度（度）
	/// </summary>
	/// <returns>登れる坂の最大角度（度）</returns>
	float GetSlopeLimit() const;

	/// <summary>
	/// 登れる坂の最大角度（度）を設定する
	/// </summary>
	/// <param name="slopeLimit">角度</param>
	void SetSlopeLimit(float slopeLimit);

	/// <summary>
	/// 乗り越えられる段差の高さ
	/// </summary>
	/// <returns>乗り越えられる段差の高さ</returns>
	float GetStepOffset() const;

	/// <summary>
	/// 乗り越えられる段差の高さを設定する
	/// </summary>
	/// <param name="stepOffset">高さ</param>
	void SetStepOffset(float stepOffset);

	/// <summary>
	/// 指定した足元の位置でのカプセルの線分を求める
	/// </summary>
	/// <param name="footPosition">足元の位置</param>
	/// <param name="outStart">線分の下端</param>
	/// <param name="outEnd">線分の上端</param>
	void GetCapsule(const Vector3& footPosition, Vector3& outStart, Vector3& outEnd) const;

private:
	// 1 回の押し出しで繰り返す最大回数
	static constexpr int MAX_RESOLVE_ITERATIONS = 4;

	// 移動を分割する最大数（すり抜け防止）
	static constexpr int MAX_SUBSTEPS = 16;

	// これより浅いめり込みは無視する
	static constexpr float RESOLVE_EPSILON = 1.0e-4f;

	// 法線の Y がこれより小さい（下向き）なら天井とみなす
	static constexpr float CEILING_NORMAL_Y = -0.5f;

	// 地面への吸着を試す最小距離
	static constexpr float MIN_SNAP_DISTANCE = 0.1f;

	// 下向きに探すときに 1 回で下げる距離
	static constexpr float SWEEP_STEP = 0.02f;

	// 当たった位置を詰める二分探索の回数
	static constexpr int SWEEP_REFINE_ITERATIONS = 6;

	/// <summary>
	/// 真下に下ろしていき、最初に足元が触れる場所を探す（段差の角などを正しく地面と判定するため）
	/// </summary>
	/// <param name="start">開始する足元の位置</param>
	/// <param name="distance">下ろす最大距離</param>
	/// <param name="outPosition">触れる直前の足元の位置（触れなければ distance だけ下げた位置）</param>
	/// <param name="outNormal">触れた面の法線</param>
	/// <param name="outPoint">触れた点</param>
	/// <returns>何かに触れたら true</returns>
	bool SweepDown(const Vector3& start, float distance, Vector3& outPosition, Vector3& outNormal, Vector3& outPoint) const;

	/// <summary>
	/// 足元の半球より下で一番深く重なっている相手を探す（横の壁や天井は無視する）
	/// </summary>
	/// <param name="position">足元の位置</param>
	/// <param name="outNormal">押し出す向き</param>
	/// <param name="outPoint">接触点</param>
	/// <returns>重なっていれば true</returns>
	bool FindGroundOverlap(const Vector3& position, Vector3& outNormal, Vector3& outPoint) const;

	/// <summary>
	/// 足元の接触が「立てる地面」かどうか（傾きが上限以内か、歩ける面の角に乗っているなら true）
	/// </summary>
	/// <param name="normal">接触の法線</param>
	/// <param name="point">接触点</param>
	/// <param name="outGroundNormal">立っている面の法線（角なら角の上の面）</param>
	/// <returns>足元の接触が「立てる地面」なら true</returns>
	bool IsWalkableContact(const Vector3& normal, const Vector3& point, Vector3& outGroundNormal) const;

	// 角の判定で、接触点からどれだけ上から下向きのレイを飛ばすか
	static constexpr float EDGE_PROBE_HEIGHT = 0.05f;

	// 角の判定で、接触点から面の内側へずらす距離
	static constexpr float EDGE_PROBE_INSET = 0.02f;

	/// <summary>
	/// 移動を分割しながら押し出す
	/// </summary>
	/// <param name="start">開始位置</param>
	/// <param name="motion">移動量</param>
	/// <param name="flags">ぶつかった場所（OR で足される）</param>
	/// <param name="groundNormal">地面の法線（接地したら更新される）</param>
	/// <param name="contacts">接触の記録（追加される）</param>
	/// <returns>押し出した後の位置</returns>
	Vector3 MoveAndResolve(const Vector3& start, const Vector3& motion, unsigned int& flags, Vector3& groundNormal, std::vector<Contact>& contacts) const;

	/// <summary>
	/// その位置でのめり込みを解消する
	/// </summary>
	/// <param name="position">足元の位置</param>
	/// <param name="flags">ぶつかった場所（OR で足される）</param>
	/// <param name="groundNormal">地面の法線（接地したら更新される）</param>
	/// <param name="contacts">接触の記録（追加される）</param>
	/// <returns>めり込みを解消した位置</returns>
	Vector3 ResolvePenetration(const Vector3& position, unsigned int& flags, Vector3& groundNormal, std::vector<Contact>& contacts) const;

	/// <summary>
	/// この移動でぶつかるかもしれない物を、広域判定でまとめて集める（移動の途中では何度も使い回す）
	/// </summary>
	/// <param name="start">動く前の足元の位置</param>
	/// <param name="motion">移動量</param>
	void GatherCandidates(const Vector3& start, const Vector3& motion);

	float radius_ = 0.35f;
	float height_ = 1.8f;
	float slopeLimit_ = 45.0f;
	float stepOffset_ = 0.3f;

	bool isGrounded_ = false;
	unsigned int collisionFlags_ = 0;
	Vector3 velocity_;
	Vector3 groundNormal_ = Vector3(0.0f, 1.0f, 0.0f);
	std::vector<Contact> contacts_;

	// 広域判定で集めた、ぶつかるかもしれない物（形は移動の間変わらないので先に求めておく）
	struct Candidate
	{
		Collider* collider = nullptr;	// コライダ
		CollisionShape shape;			// ワールド座標での形
	};
	std::vector<Candidate> candidates_;
	std::vector<Collider*> queryBuffer_;
};
