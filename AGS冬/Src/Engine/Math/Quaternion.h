#pragma once

#include "Engine/Math/Vector3.h"

// 回転を表すクォータニオン（Unity の Quaternion 相当）
// オイラー角は度で扱い、回転順は Unity と同じ Z → X → Y。
struct Quaternion
{
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;
	float w = 1.0f;

	static const Quaternion IDENTITY;

	Quaternion();

	/// <summary>
	/// 成分から作る
	/// </summary>
	/// <param name="x">X 成分</param>
	/// <param name="y">Y 成分</param>
	/// <param name="z">Z 成分</param>
	/// <param name="w">W 成分</param>
	Quaternion(float x, float y, float z, float w);

	/// <summary>
	/// オイラー角（度）から作る
	/// </summary>
	/// <param name="x">X 軸回り（ピッチ。正で下を向く）</param>
	/// <param name="y">Y 軸回り（ヨー。正で右を向く）</param>
	/// <param name="z">Z 軸回り（ロール）</param>
	/// <returns>回転</returns>
	static Quaternion Euler(float x, float y, float z);

	/// <summary>
	/// オイラー角（度）から作る
	/// </summary>
	/// <param name="euler">(x, y, z) の角度</param>
	/// <returns>回転</returns>
	static Quaternion Euler(const Vector3& euler);

	/// <summary>
	/// 軸の回りに angle 度回す回転を作る
	/// </summary>
	/// <param name="angle">角度（度）</param>
	/// <param name="axis">回転軸</param>
	/// <returns>回転</returns>
	static Quaternion AngleAxis(float angle, const Vector3& axis);

	/// <summary>
	/// forward を前、up を上に向ける回転を作る
	/// </summary>
	/// <param name="forward">前方向</param>
	/// <param name="up">上方向の目安</param>
	/// <returns>回転</returns>
	static Quaternion LookRotation(const Vector3& forward, const Vector3& up = Vector3::UP);

	/// <summary>
	/// 球面線形補間（t は 0〜1 に収める）
	/// </summary>
	/// <param name="a">開始</param>
	/// <param name="b">終了</param>
	/// <param name="t">割合</param>
	/// <returns>補間した回転</returns>
	static Quaternion Slerp(const Quaternion& a, const Quaternion& b, float t);

	/// <summary>
	/// from から to へ最大 maxDegreesDelta 度だけ回す
	/// </summary>
	/// <param name="from">現在の回転</param>
	/// <param name="to">目標の回転</param>
	/// <param name="maxDegreesDelta">1 回で回せる最大角度（度）</param>
	/// <returns>回した後の回転</returns>
	static Quaternion RotateTowards(const Quaternion& from, const Quaternion& to, float maxDegreesDelta);

	/// <summary>
	/// 2 つの回転の間の角度（度）
	/// </summary>
	/// <param name="a">回転1</param>
	/// <param name="b">回転2</param>
	/// <returns>角度（度）</returns>
	static float Angle(const Quaternion& a, const Quaternion& b);

	/// <summary>
	/// 内積
	/// </summary>
	/// <param name="a">回転1</param>
	/// <param name="b">回転2</param>
	/// <returns>内積</returns>
	static float Dot(const Quaternion& a, const Quaternion& b);

	/// <summary>
	/// 逆回転
	/// </summary>
	/// <param name="rotation">回転</param>
	/// <returns>逆回転</returns>
	static Quaternion Inverse(const Quaternion& rotation);

	/// <summary>
	/// 長さ 1 にした回転を返す
	/// </summary>
	/// <returns>長さ 1 にした回転</returns>
	Quaternion Normalized() const;

	/// <summary>
	/// オイラー角（度、0〜360）を返す
	/// </summary>
	/// <returns>オイラー角（度、0〜360）</returns>
	Vector3 GetEulerAngles() const;

	/// <summary>
	/// 回転の合成（other を回してから this を回す）
	/// </summary>
	/// <param name="other">先に回す回転</param>
	/// <returns>合成した回転</returns>
	Quaternion operator*(const Quaternion& other) const;

	/// <summary>
	/// ベクトルを回転させる
	/// </summary>
	/// <param name="vector">ベクトル</param>
	/// <returns>回転させたベクトル</returns>
	Vector3 operator*(const Vector3& vector) const;
};
