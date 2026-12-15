#pragma once

// 数学関数と定数（Unity の Mathf 相当）
namespace Mathf
{
	constexpr float PI = 3.14159265358979f;
	constexpr float DEG2RAD = PI / 180.0f;
	constexpr float RAD2DEG = 180.0f / PI;
	constexpr float EPSILON = 1.0e-6f;
	constexpr float INFINITY_VALUE = 3.402823466e+38f;

	/// <summary>
	/// 値を範囲内に収める
	/// </summary>
	/// <param name="value">値</param>
	/// <param name="min">最小値</param>
	/// <param name="max">最大値</param>
	/// <returns>範囲内に収めた値</returns>
	float Clamp(float value, float min, float max);

	/// <summary>
	/// 値を 0〜1 に収める
	/// </summary>
	/// <param name="value">値</param>
	/// <returns>0〜1 に収めた値</returns>
	float Clamp01(float value);

	/// <summary>
	/// 小さいほうを返す
	/// </summary>
	/// <param name="a">値1</param>
	/// <param name="b">値2</param>
	/// <returns>小さいほう</returns>
	float Min(float a, float b);

	/// <summary>
	/// 大きいほうを返す
	/// </summary>
	/// <param name="a">値1</param>
	/// <param name="b">値2</param>
	/// <returns>大きいほう</returns>
	float Max(float a, float b);

	/// <summary>
	/// 絶対値を返す
	/// </summary>
	/// <param name="value">値</param>
	/// <returns>絶対値</returns>
	float Abs(float value);

	/// <summary>
	/// 符号を返す（0 以上なら 1、負なら -1）
	/// </summary>
	/// <param name="value">値</param>
	/// <returns>符号</returns>
	float Sign(float value);

	/// <summary>
	/// 線形補間（t は 0〜1 に収める）
	/// </summary>
	/// <param name="a">開始値</param>
	/// <param name="b">終了値</param>
	/// <param name="t">割合</param>
	/// <returns>補間した値</returns>
	float Lerp(float a, float b, float t);

	/// <summary>
	/// current から target へ最大 maxDelta だけ近づける
	/// </summary>
	/// <param name="current">現在値</param>
	/// <param name="target">目標値</param>
	/// <param name="maxDelta">1 回で動かせる最大量</param>
	/// <returns>近づけた値</returns>
	float MoveTowards(float current, float target, float maxDelta);

	/// <summary>
	/// 2 つの角度（度）の差を -180〜180 で返す
	/// </summary>
	/// <param name="current">現在の角度</param>
	/// <param name="target">目標の角度</param>
	/// <returns>角度の差（度、-180〜180）</returns>
	float DeltaAngle(float current, float target);

	/// <summary>
	/// 値を 0〜length の範囲で繰り返す
	/// </summary>
	/// <param name="t">値</param>
	/// <param name="length">範囲の長さ</param>
	/// <returns>0〜length の値</returns>
	float Repeat(float t, float length);

	/// <summary>
	/// 2 つの値がほぼ等しいか
	/// </summary>
	/// <param name="a">値1</param>
	/// <param name="b">値2</param>
	/// <returns>2 つの値がほぼ等しいなら true</returns>
	bool Approximately(float a, float b);

	/// <summary>
	/// バネのようになめらかに目標へ近づける（Unity の SmoothDamp）
	/// </summary>
	/// <param name="current">現在値</param>
	/// <param name="target">目標値</param>
	/// <param name="currentVelocity">現在の速度（呼び出しごとに更新される）</param>
	/// <param name="smoothTime">目標に届くまでのおおよその時間（秒）</param>
	/// <param name="deltaTime">経過時間（秒）</param>
	/// <returns>次の値</returns>
	float SmoothDamp(float current, float target, float& currentVelocity, float smoothTime, float deltaTime);
}
