#pragma once

#include <cmath>
#include "types.h"

namespace Utils
{
	struct Rotation
	{
		double yaw;
		double pitch;
	};

	struct RotationF
	{
		float yaw;
		float pitch;
	};


	double WrapTo180(double value);
	Rotation GetAngles(const Vec3d& a, const Vec3d& b);
	RotationF GetAnglesF(const Vec3& a, const Vec3& b);

	Vec3 GetClosestPointF(const BBox& bb, const Vec3& from);
	Vec3d GetClosestPoint(const BBoxd& bb, const Vec3d& from);
}
