#include "pch.h"
#include "types.h"

constexpr bool Vec2::operator==(const Vec2& v) const
{
	return x == v.x && y == v.y;
}

Vec2 Vec2::operator+(const Vec2& v) const
{
	return { x + v.x, y + v.y };
}

Vec2 Vec2::operator-(const Vec2& v) const
{
	return { x - v.x, y - v.y };
}

Vec2 Vec2::operator*(float s) const
{
	return { x * s, y * s };
}

Vec2 Vec2::operator/(float s) const
{
	return { x / s, y / s };
}

void Vec2::operator-=(const Vec2& v)
{
	x -= v.x;
	y -= v.y;
}

float Vec2::dist(const Vec2& v) const
{
	return sqrt((x - v.x) * (x - v.x) + (y - v.y) * (y - v.y));
}

bool Vec3::operator==(const Vec3& v) const
{
	return fabs(x - v.x) < FLT_EPSILON && fabs(y - v.y) < FLT_EPSILON && fabs(z - v.z) < FLT_EPSILON;
}

Vec3 Vec3::operator+(const Vec3& v) const
{
	return { x + v.x, y + v.y, z + v.z };
}

Vec3 Vec3::operator-(const Vec3& v) const
{
	return { x - v.x, y - v.y, z - v.z };
}

Vec3 Vec3::operator*(float s) const
{
	return { x * s, y * s, z * s };
}

Vec3 Vec3::operator/(float s) const
{
	return { x / s, y / s, z / s };
}

float Vec3::dist(const Vec3& v) const
{
	return sqrt((x - v.x) * (x - v.x) + (y - v.y) * (y - v.y) + (z - v.z) * (z - v.z));
}

float Vec3::dot(const Vec3& v) const
{
	return x * v.x + y * v.y + z * v.z;
}

Vec3 Vec3::cross(const Vec3& v) const
{
	return
	{
			y * v.z - z * v.y,
			z * v.x - x * v.z,
			x * v.y - y * v.x
	};
}

Vec3 Vec3::normalize(const Vec3& v)
{
	float length = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
	if (length > 0.0f)
	{
		float invLength = 1.0f / length;
		return { v.x * invLength, v.y * invLength, v.z * invLength };
	}
	else
	{
		return { 0.0f, 0.0f, 0.0f };
	}
}

float Vec3::length() const
{
	return std::sqrt(x * x + y * y + z * z);
}

float Vec3::length_squared() const
{
	return x * x + y * y + z * z;
}

bool Vec3i::operator==(const Vec3i& v) const
{
	return x == v.x && y == v.y;
}

Vec3i Vec3i::operator+(const Vec3i& v) const
{
	return { x + v.x, y + v.y, z + v.z };
}

Vec3i Vec3i::operator-(const Vec3i& v) const
{
	return { x - v.x, y - v.y, z - v.z };
}

Vec3i Vec3i::operator*(int s) const
{
	return { x * s, y * s, z * s };
}

Vec3i Vec3i::operator/(int s) const
{
	return { x / s, y / s, z / s };
}

float Vec3i::dist(const Vec3i& v) const
{
	return (float)sqrt((x - v.x) * (x - v.x) + (y - v.y) * (y - v.y) + (z - v.z) * (z - v.z));
}

int Vec3i::dot(const Vec3i& v) const
{
	return x * v.x + y * v.y + z * v.z;
}

Vec3i Vec3i::cross(const Vec3i& v) const
{
	return
	{
			y * v.z - z * v.y,
			z * v.x - x * v.z,
			x * v.y - y * v.x
	};
}

float Vec3i::length() const
{
	return (float)std::sqrt(x * x + y * y + z * z);
}

int Vec3i::length_squared() const
{
	return x * x + y * y + z * z;
}

bool Vec3d::operator==(const Vec3d& v) const
{
	return fabs(x - v.x) < DBL_EPSILON && fabs(y - v.y) < DBL_EPSILON && fabs(z - v.z) < DBL_EPSILON;
}

Vec3d Vec3d::operator+(const Vec3d& v) const
{
	return { x + v.x, y + v.y, z + v.z };
}

Vec3d Vec3d::operator-(const Vec3d& v) const
{
	return { x - v.x, y - v.y, z - v.z };
}

Vec3d Vec3d::operator*(int s) const
{
	return { x * s, y * s, z * s };
}

Vec3d Vec3d::operator/(int s) const
{
	return { x / s, y / s, z / s };
}

float Vec3d::dist(const Vec3d& v) const
{
	return (float)sqrt((x - v.x) * (x - v.x) + (y - v.y) * (y - v.y) + (z - v.z) * (z - v.z));
}

int Vec3d::dot(const Vec3d& v) const
{
	return x * v.x + y * v.y + z * v.z;
}

Vec3d Vec3d::normalize() const
{
	float length = std::sqrt(x * x + y * y + z * z);
	if (length > 0)
	{
		float invLength = 1.0 / length;
		return { x * invLength, y * invLength, z * invLength };
	}
	else
	{
		return { 0.0, 0.0, 0.0 };
	}
}

Vec3d Vec3d::cross(const Vec3d& v) const
{
	return
	{
			y * v.z - z * v.y,
			z * v.x - x * v.z,
			x * v.y - y * v.x
	};
}

float Vec3d::length() const
{
	return (float)std::sqrt(x * x + y * y + z * z);
}

int Vec3d::length_squared() const
{
	return x * x + y * y + z * z;
}

Vec4 Vec4::operator+(const Vec4& v) const
{
	return { x + v.x, y + v.y, z + v.z, w + v.w };
}

Vec4 Vec4::operator-(const Vec4& v) const
{
	return { x - v.x, y - v.y, z - v.z, w - v.w };
}

Vec4 Vec4::operator*(float s) const
{
	return { x * s, y * s, z * s, w * s };
}

Vec4 Vec4::operator/(float s) const
{
	return { x / s, y / s, z / s, w / s };
}

bool Vec2d::operator==(const Vec2d& v) const
{
	return x == v.x && y == v.y;
}

Vec2d Vec2d::operator+(const Vec2d& v) const
{
	return { x + v.x, y + v.y };
}

Vec2d Vec2d::operator-(const Vec2d& v) const
{
	return { x - v.x, y - v.y };
}

Vec2d Vec2d::operator*(double s) const
{
	return { x * s, y * s };
}

Vec2d Vec2d::operator/(double s) const
{
	return { x / s, y / s };
}

double Vec2d::dist(const Vec2d& v) const
{
	return sqrt((x - v.x) * (x - v.x) + (y - v.y) * (y - v.y));
}

bool Vec2i::operator==(const Vec2i& v) const
{
	return x == v.x && y == v.y;
}

Vec2i Vec2i::operator+(const Vec2i& v) const
{
	return { x + v.x, y + v.y };
}

Vec2i Vec2i::operator-(const Vec2i& v) const
{
	return { x - v.x, y - v.y };
}

Vec2i Vec2i::operator*(int s) const
{
	return { x * s, y * s };
}

Vec2i Vec2i::operator/(int s) const
{
	return { x / s, y / s };
}

Vec2i Vec2i::operator/(const Vec2i& v) const
{
	return { x / v.x, y / v.y };
}

void Vec2i::operator*=(float v)
{
	x = (int)round((float)x * v);
	y = (int)round((float)y * v);
}

Vec2i Vec2i::abs() const
{
	return { std::abs(x), std::abs(y) };
}
