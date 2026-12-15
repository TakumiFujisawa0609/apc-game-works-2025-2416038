#include "Engine/Math/Color.h"

#include <DxLib.h>
#include "Engine/Math/Mathf.h"

const Color Color::WHITE = Color(1.0f, 1.0f, 1.0f);
const Color Color::BLACK = Color(0.0f, 0.0f, 0.0f);
const Color Color::GRAY = Color(0.5f, 0.5f, 0.5f);
const Color Color::RED = Color(1.0f, 0.0f, 0.0f);
const Color Color::GREEN = Color(0.0f, 1.0f, 0.0f);
const Color Color::BLUE = Color(0.0f, 0.0f, 1.0f);
const Color Color::YELLOW = Color(1.0f, 0.92f, 0.016f);
const Color Color::CYAN = Color(0.0f, 1.0f, 1.0f);
const Color Color::MAGENTA = Color(1.0f, 0.0f, 1.0f);
const Color Color::ORANGE = Color(1.0f, 0.55f, 0.0f);

Color::Color()
{
}

Color::Color(float r, float g, float b, float a)
	: r(r), g(g), b(b), a(a)
{
}

Color Color::FromBytes(int r, int g, int b, int a)
{
	return Color(r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f);
}

Color Color::Lerp(const Color& from, const Color& to, float t)
{
	t = Mathf::Clamp01(t);
	return Color(
		from.r + (to.r - from.r) * t,
		from.g + (to.g - from.g) * t,
		from.b + (to.b - from.b) * t,
		from.a + (to.a - from.a) * t);
}

unsigned int Color::ToDxColor() const
{
	return GetColor(
		static_cast<int>(Mathf::Clamp01(r) * 255.0f),
		static_cast<int>(Mathf::Clamp01(g) * 255.0f),
		static_cast<int>(Mathf::Clamp01(b) * 255.0f));
}

Color Color::WithAlpha(float alpha) const
{
	return Color(r, g, b, alpha);
}

Color Color::operator*(float scale) const
{
	return Color(r * scale, g * scale, b * scale, a);
}
