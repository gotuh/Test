#pragma once

#include "jni.h"

namespace MC
{
	enum class MOUSE_OVER 
	{
		AIR,
		BLOCK,
	};

	jclass GetVec3Class(JNIEnv* env);
	jclass GetVec3iClass(JNIEnv* env);
	jclass GetMinecraftClass(JNIEnv* env);
	jclass GetTimerClass(JNIEnv* env);
	jclass GetEntityPotionClass(JNIEnv* env);
	jclass GetEntityThrowable(JNIEnv* env);
	jclass GetEntityLivingBaseClass(JNIEnv* env);
	jclass GetEntityItemClass(JNIEnv* env);

	jobject GetMinecraft(JNIEnv* env);
	jobject GetWorld(JNIEnv* env);
	jobject GetLocalPlayer(JNIEnv* env);

	MOUSE_OVER GetMouseOverType(JNIEnv* env);

	float GetRenderPartialTick(JNIEnv* env);
	float GetPartialTick(JNIEnv* env);
	bool IsInInventory(JNIEnv* env);
	void Clean(JNIEnv* env);
}