#pragma once

#include "mc/mc_vars.h"
#include "types.h"

namespace MC
{
	enum class RAYTRACE_BLOCKS_RESULT
	{
		HIT,					// hit a block
		HIT_FROM_AIRBLOCK,		// hit a block but ray origin was airblock
		NO_HIT,					// the void
		ERR					// debugging purposes
	};

	jclass GetWorldClass(JNIEnv* env);

	// all jobjects in the vector are valid
	const std::vector<jobject>& GetPlayers(jobject world, JNIEnv* env);
	const std::vector<jobject>& GetEntities(jobject world, JNIEnv* env);
	RAYTRACE_BLOCKS_RESULT RayTraceBlocks(JNIEnv* env, const Vec3d& from, const Vec3d& direction, Vec3i& result, bool stopOnLiquid = false, int subtractY = 2);
	//bool IsInEntities();
}
