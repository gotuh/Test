#pragma once

#include "types.h"
#include "jni.h"

#include <array>

namespace Player
{
	Vec3d GetPosition(jobject player, JNIEnv* env);
	Vec3d GetPositionLastTick(jobject player, JNIEnv* env);
	float GetYaw(jobject player, JNIEnv* env);
	float GetPitch(jobject player, JNIEnv* env);
	int GetHurtTime(jobject player, JNIEnv* env);
	bool IsSprinting(jobject player, JNIEnv* env);
	bool IsInvisible(jobject player, JNIEnv* env);

	std::string GetSlotAt(jobject player, int slot, JNIEnv* env);
	std::string GetHeldItemName(jobject player, JNIEnv* env);

	// don't use
	std::array<std::string, 36> GetInventory(jobject player, JNIEnv* env);

	double GetMotionX(jobject player, JNIEnv* env);
	double GetMotionY(jobject player, JNIEnv* env);
	double GetMotionZ(jobject player, JNIEnv* env);

	bool IsSwingInProgress(jobject player, JNIEnv* env);
}
