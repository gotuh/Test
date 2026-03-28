#pragma once

#include "jni.h"

template<typename T>
T GetObjectField(jobject obj, JNIEnv* env, std::string_view name, std::string_view type)
{
	jclass obj_cls = env->GetObjectClass(obj);

	if (!obj_cls)
		return {};

	env->DeleteLocalRef(obj_cls);
}
