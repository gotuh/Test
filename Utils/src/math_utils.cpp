#include "pch.h"
#include "math_utils.h"

#include <numbers>

namespace Utils
{

	double WrapTo180(double value)
	{
		double res = std::fmod(value + 180, 360);
		if (res < 0)
			res += 360;
		return res - 180;
	}

	Rotation GetAngles(const Vec3d& a, const Vec3d& b)
	{
		double d_x = b.x - a.x;
		double d_y = b.y - a.y;
		double d_z = b.z - a.z;

		double hypothenuse = sqrt(d_x * d_x + d_z * d_z);
		double yaw = atan2(d_z, d_x) * 180 / std::numbers::pi_v<double> - 90;
		double pitch = -atan2(d_y, hypothenuse) * 180 / std::numbers::pi_v<double>;

		return { yaw, pitch };
	}

	Vec3 GetClosestPointF(const BBox& bb, const Vec3& from)
	{
		Vec3 closest;

		closest.x = std::clamp(from.x, bb.min.x, bb.max.x);
		closest.y = std::clamp(from.y, bb.min.y, bb.max.y);
		closest.z = std::clamp(from.z, bb.min.z, bb.max.z);

		return closest;
	}


	Vec3d GetClosestPoint(const BBoxd& bb, const Vec3d& from)
	{
		Vec3d closest;

		closest.x = std::clamp(from.x, bb.min.x, bb.max.x);
		closest.y = std::clamp(from.y, bb.min.y, bb.max.y);
		closest.z = std::clamp(from.z, bb.min.z, bb.max.z);

		return closest;
	}

	RotationF GetAnglesF(const Vec3& a, const Vec3& b)
	{
		float d_x = b.x - a.x;
		float d_y = b.y - a.y;
		float d_z = b.z - a.z;

		float hypothenuse = sqrtf(d_x * d_x + d_z * d_z);
		float yaw = atan2f(d_z, d_x) * 180 / std::numbers::pi_v<float> -90;
		float pitch = -atan2f(d_y, hypothenuse) * 180 / std::numbers::pi_v<float>;

		return { yaw, pitch };
	}

}
