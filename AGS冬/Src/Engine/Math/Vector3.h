#pragma once

namespace DxLib
{
	struct tagVECTOR;
}

// 3 次元ベクトル（Unity の Vector3 相当。左手系・Y が上・Z が前）
struct Vector3
{
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;

	static const Vector3 ZERO;
	static const Vector3 ONE;
	static const Vector3 UP;
	static const Vector3 DOWN;
	static const Vector3 RIGHT;
	static const Vector3 LEFT;
	static const Vector3 FORWARD;
	static const Vector3 BACK;

	Vector3();

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="x">X 成分</param>
	/// <param name="y">Y 成分</param>
	/// <param name="z">Z 成分</param>
	Vector3(float x, float y, float z);

	/// <summary>
	/// 長さを返す
	/// </summary>
	/// <returns>長さ</returns>
	float Magnitude() const;

	/// <summary>
	/// 長さの 2 乗を返す
	/// </summary>
	/// <returns>長さの 2 乗</returns>
	float SqrMagnitude() const;

	/// <summary>
	/// 長さ 1 にしたベクトルを返す（長さ 0 なら ZERO）
	/// </summary>
	/// <returns>長さ 1 にしたベクトル</returns>
	Vector3 Normalized() const;

	/// <summary>
	/// 自分自身を長さ 1 にする
	/// </summary>
	void Normalize();

	/// <summary>
	/// DxLib の VECTOR に変換する
	/// </summary>
	/// <returns>DxLib の VECTOR</returns>
	DxLib::tagVECTOR ToDxVector() const;

	/// <summary>
	/// DxLib の VECTOR から作る
	/// </summary>
	/// <param name="vector">DxLib のベクトル</param>
	/// <returns>ベクトル</returns>
	static Vector3 FromDxVector(const DxLib::tagVECTOR& vector);

	/// <summary>
	/// 内積
	/// </summary>
	/// <param name="a">ベクトル1</param>
	/// <param name="b">ベクトル2</param>
	/// <returns>内積</returns>
	static float Dot(const Vector3& a, const Vector3& b);

	/// <summary>
	/// 外積（左手系で a から b へ時計回りの向き）
	/// </summary>
	/// <param name="a">ベクトル1</param>
	/// <param name="b">ベクトル2</param>
	/// <returns>外積</returns>
	static Vector3 Cross(const Vector3& a, const Vector3& b);

	/// <summary>
	/// 2 点間の距離
	/// </summary>
	/// <param name="a">点1</param>
	/// <param name="b">点2</param>
	/// <returns>距離</returns>
	static float Distance(const Vector3& a, const Vector3& b);

	/// <summary>
	/// 成分ごとの掛け算
	/// </summary>
	/// <param name="a">ベクトル1</param>
	/// <param name="b">ベクトル2</param>
	/// <returns>成分ごとに掛けたベクトル</returns>
	static Vector3 Scale(const Vector3& a, const Vector3& b);

	/// <summary>
	/// 線形補間（t は 0〜1 に収める）
	/// </summary>
	/// <param name="a">開始</param>
	/// <param name="b">終了</param>
	/// <param name="t">割合</param>
	/// <returns>補間したベクトル</returns>
	static Vector3 Lerp(const Vector3& a, const Vector3& b, float t);

	/// <summary>
	/// current から target へ最大 maxDistanceDelta だけ近づける
	/// </summary>
	/// <param name="current">現在値</param>
	/// <param name="target">目標値</param>
	/// <param name="maxDistanceDelta">1 回で動かせる最大距離</param>
	/// <returns>近づけた位置</returns>
	static Vector3 MoveTowards(const Vector3& current, const Vector3& target, float maxDistanceDelta);

	/// <summary>
	/// 長さを maxLength 以下に収める
	/// </summary>
	/// <param name="vector">元のベクトル</param>
	/// <param name="maxLength">最大の長さ</param>
	/// <returns>長さを収めたベクトル</returns>
	static Vector3 ClampMagnitude(const Vector3& vector, float maxLength);

	/// <summary>
	/// 平面に投影する（法線方向の成分を取り除く）
	/// </summary>
	/// <param name="vector">元のベクトル</param>
	/// <param name="planeNormal">平面の法線（長さ 1）</param>
	/// <returns>投影したベクトル</returns>
	static Vector3 ProjectOnPlane(const Vector3& vector, const Vector3& planeNormal);

	/// <summary>
	/// 2 つのベクトルのなす角（度）
	/// </summary>
	/// <param name="from">ベクトル1</param>
	/// <param name="to">ベクトル2</param>
	/// <returns>角度（度、0〜180）</returns>
	static float Angle(const Vector3& from, const Vector3& to);

	/// <summary>
	/// バネのようになめらかに目標へ近づける（Unity の SmoothDamp）
	/// </summary>
	/// <param name="current">現在値</param>
	/// <param name="target">目標値</param>
	/// <param name="currentVelocity">現在の速度（呼び出しごとに更新される）</param>
	/// <param name="smoothTime">目標に届くまでのおおよその時間（秒）</param>
	/// <param name="deltaTime">経過時間（秒）</param>
	/// <returns>次の位置</returns>
	static Vector3 SmoothDamp(const Vector3& current, const Vector3& target, Vector3& currentVelocity, float smoothTime, float deltaTime);

	Vector3 operator+(const Vector3& other) const;
	Vector3 operator-(const Vector3& other) const;
	Vector3 operator-() const;
	Vector3 operator*(float scalar) const;
	Vector3 operator/(float scalar) const;
	Vector3& operator+=(const Vector3& other);
	Vector3& operator-=(const Vector3& other);
	Vector3& operator*=(float scalar);
	Vector3& operator/=(float scalar);
	bool operator==(const Vector3& other) const;
	bool operator!=(const Vector3& other) const;
};

/// <summary>
/// スカラー × ベクトル
/// </summary>
/// <param name="scalar">スカラー</param>
/// <param name="vector">ベクトル</param>
/// <returns>掛けたベクトル</returns>
Vector3 operator*(float scalar, const Vector3& vector);
