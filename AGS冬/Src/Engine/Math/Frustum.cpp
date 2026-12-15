#include "Engine/Math/Frustum.h"

#include <DxLib.h>
#include "Engine/Math/Mathf.h"

Frustum::Frustum()
{
}

Frustum Frustum::FromMatrix(const MATRIX& viewProjection)
{
	// クリップ座標 = (x, y, z, 1) × M なので、クリップ座標の各成分は M の「列」との内積になる。
	// 中にある条件 -w <= x <= w、-w <= y <= w、0 <= z <= w を、列の足し引きで平面の式にする
	const float (&m)[4][4] = viewProjection.m;
	auto column = [&m](int index, float out[4])
	{
		for (int row = 0; row < 4; ++row)
		{
			out[row] = m[row][index];
		}
	};
	float x[4];
	float y[4];
	float z[4];
	float w[4];
	column(0, x);
	column(1, y);
	column(2, z);
	column(3, w);

	Frustum frustum;
	frustum.planes_[LEFT] = Plane(w[0] + x[0], w[1] + x[1], w[2] + x[2], w[3] + x[3]);
	frustum.planes_[RIGHT] = Plane(w[0] - x[0], w[1] - x[1], w[2] - x[2], w[3] - x[3]);
	frustum.planes_[BOTTOM] = Plane(w[0] + y[0], w[1] + y[1], w[2] + y[2], w[3] + y[3]);
	frustum.planes_[TOP] = Plane(w[0] - y[0], w[1] - y[1], w[2] - y[2], w[3] - y[3]);
	frustum.planes_[NEAR_PLANE] = Plane(z[0], z[1], z[2], z[3]);
	frustum.planes_[FAR_PLANE] = Plane(w[0] - z[0], w[1] - z[1], w[2] - z[2], w[3] - z[3]);

	// 角は、クリップ空間の箱の角を逆行列で戻して求める（デバッグ表示用）
	const MATRIX inverse = MInverse(viewProjection);
	const float cornerX[4] = { -1.0f, 1.0f, 1.0f, -1.0f };
	const float cornerY[4] = { -1.0f, -1.0f, 1.0f, 1.0f };
	for (int i = 0; i < CORNER_COUNT; ++i)
	{
		const float cx = cornerX[i % 4];
		const float cy = cornerY[i % 4];
		const float cz = i < 4 ? 0.0f : 1.0f;
		float result[4];
		for (int col = 0; col < 4; ++col)
		{
			result[col] = cx * inverse.m[0][col] + cy * inverse.m[1][col] + cz * inverse.m[2][col] + inverse.m[3][col];
		}
		const float inverseW = Mathf::Abs(result[3]) > 1.0e-8f ? 1.0f / result[3] : 0.0f;
		frustum.corners_[i] = Vector3(result[0] * inverseW, result[1] * inverseW, result[2] * inverseW);
	}
	return frustum;
}

FRUSTUM_TEST Frustum::Test(const Bounds& bounds) const
{
	// 箱を「中心 ± 半分の大きさ」で考え、平面の法線方向への箱の厚み（半分）r と中心の距離 s を比べる。
	// s + r < 0 なら箱全体が裏側（外）、s - r < 0 なら平面をまたいでいる
	const Vector3 center = bounds.GetCenter();
	const Vector3 extents = bounds.GetExtents();
	FRUSTUM_TEST result = FRUSTUM_TEST::INSIDE;
	for (const Plane& plane : planes_)
	{
		const Vector3& normal = plane.GetNormal();
		const float r = extents.x * Mathf::Abs(normal.x) + extents.y * Mathf::Abs(normal.y) + extents.z * Mathf::Abs(normal.z);
		const float s = plane.GetDistanceToPoint(center);
		if (s + r < 0.0f)
		{
			return FRUSTUM_TEST::OUTSIDE;
		}
		if (s - r < 0.0f)
		{
			result = FRUSTUM_TEST::INTERSECT;
		}
	}
	return result;
}

bool Frustum::Intersects(const Bounds& bounds) const
{
	return Test(bounds) != FRUSTUM_TEST::OUTSIDE;
}

const Plane& Frustum::GetPlane(int index) const
{
	return planes_[index];
}

const std::array<Vector3, Frustum::CORNER_COUNT>& Frustum::GetCorners() const
{
	return corners_;
}
