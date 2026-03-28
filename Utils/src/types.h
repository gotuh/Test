#pragma once

#include <iostream>
#include <numbers>

struct Vec2
{
	Vec2(float x, float y) : x(x), y(y) {}
	Vec2() = default;

	float x, y;

	Vec2 operator+(const Vec2& v) const;

	Vec2 operator-(const Vec2& v) const;

	Vec2 operator*(float s) const;

	Vec2 operator/(float s) const;

	void operator-=(const Vec2& v);

	constexpr bool operator==(const Vec2& v) const;

	float dist(const Vec2& v) const;
};

struct Vec2d
{
	Vec2d(double x, double y) : x(x), y(y) {}
	Vec2d() = default;

	double x, y;

	Vec2d operator+(const Vec2d& v) const;
	Vec2d operator-(const Vec2d& v) const;
	Vec2d operator*(double s) const;
	Vec2d operator/(double s) const;
	bool operator==(const Vec2d& v) const;

	double dist(const Vec2d& v) const;
};

struct Vec2i
{
	Vec2i(int x, int y) : x(x), y(y) {}
	Vec2i() = default;

	int x, y;

	Vec2i operator+(const Vec2i& v) const;
	Vec2i operator-(const Vec2i& v) const;
	Vec2i operator*(int s) const;
	Vec2i operator/(int s) const;
	Vec2i operator/(const Vec2i& v) const;
	
	void operator*=(float v);
	bool operator==(const Vec2i& v) const;

	Vec2i abs() const;
};

struct Vec3
{
	Vec3(float x, float y, float z) : x(x), y(y), z(z) {}
	Vec3() : x(0), y(0), z(0) {}

	float x, y, z;

	Vec3 operator+(const Vec3& v) const;

	Vec3 operator-(const Vec3& v) const;

	Vec3 operator*(float s) const;

	Vec3 operator/(float s) const;

	bool operator==(const Vec3& v) const;

	float dist(const Vec3& v) const;

	float dot(const Vec3& v) const;

	Vec3 cross(const Vec3& v) const;

	static Vec3 normalize(const Vec3& v);

	float length() const;

	float length_squared() const;
};

struct Vec3i
{
	Vec3i(int x, int y, int z) : x(x), y(y), z(z) {}
	Vec3i() : x(0), y(0), z(0) {}

	int x, y, z;

	Vec3i operator+(const Vec3i& v) const;

	Vec3i operator-(const Vec3i& v) const;

	Vec3i operator*(int s) const;

	Vec3i operator/(int s) const;

	bool operator==(const Vec3i& v) const;

	float dist(const Vec3i& v) const;

	int dot(const Vec3i& v) const;

	Vec3i cross(const Vec3i& v) const;

	float length() const;

	int length_squared() const;
};

struct Vec3d
{
	Vec3d(double x, double y, double z) : x(x), y(y), z(z) {}
	Vec3d() : x(0), y(0), z(0) {}

	double x, y, z;

	Vec3d operator+(const Vec3d& v) const;

	Vec3d operator-(const Vec3d& v) const;

	Vec3d operator*(int s) const;

	Vec3d operator/(int s) const;

	bool operator==(const Vec3d& v) const;

	float dist(const Vec3d& v) const;

	int dot(const Vec3d& v) const;

	Vec3d normalize() const;

	Vec3d cross(const Vec3d& v) const;

	float length() const;

	int length_squared() const;
};

struct Vec4
{
	Vec4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}
	Vec4() = default;
	float x, y, z, w;

	Vec4 operator+(const Vec4& v) const;

	Vec4 operator-(const Vec4& v) const;

	Vec4 operator*(float s) const;

	Vec4 operator/(float s) const;
};

struct BBox
{
	BBox(const Vec3& vmin, const Vec3& vmax)
	{
		min = vmin;
		max = vmax;
	}

	Vec3 min, max;
};


struct BBoxd
{
	BBoxd(const Vec3d& vmin, const Vec3d& vmax)
	{
		min = vmin;
		max = vmax;
	}

	Vec3d min, max;
};

inline std::ostream& operator<<(std::ostream& o, const Vec3d& vec)
{
	o << '(' << vec.x << ' ' << vec.y << ' ' << vec.z << ')';
	return o;
}

inline Vec3d YawPitchToVec3d(double yaw, double pitch)
{
	constexpr double deg_to_rad = std::numbers::pi_v<double> / 180.0f;
	yaw *= deg_to_rad;
	pitch *= deg_to_rad;

	// Calculate the vector components
	double x = std::cos(yaw) * std::cos(pitch);
	double y = std::sin(pitch);
	double z = std::sin(yaw) * std::cos(pitch);

	// y
	return { -z, -y, x };
}
