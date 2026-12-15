#pragma once

// 2 次元ベクトル（入力の軸やスクリーン座標に使う）
struct Vector2
{
	float x = 0.0f;
	float y = 0.0f;

	static const Vector2 ZERO;
	static const Vector2 ONE;

	Vector2();

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="x">X 成分</param>
	/// <param name="y">Y 成分</param>
	Vector2(float x, float y);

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
	Vector2 Normalized() const;

	/// <summary>
	/// 長さを maxLength 以下に収めたベクトルを返す
	/// </summary>
	/// <param name="vector">元のベクトル</param>
	/// <param name="maxLength">最大の長さ</param>
	/// <returns>長さを maxLength 以下に収めたベクトル</returns>
	static Vector2 ClampMagnitude(const Vector2& vector, float maxLength);

	Vector2 operator+(const Vector2& other) const;
	Vector2 operator-(const Vector2& other) const;
	Vector2 operator*(float scalar) const;
	Vector2 operator/(float scalar) const;
	Vector2& operator+=(const Vector2& other);
	Vector2& operator-=(const Vector2& other);
};
