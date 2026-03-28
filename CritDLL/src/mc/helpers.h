#pragma once

#include "jni.h"

namespace MC
{
	jclass findclass(JNIEnv* env, const char* cls_name);

	std::string jstring2string(jstring j_str, JNIEnv* env);

	void loop_through_class(const jclass klass, JNIEnv* env, jobject obj = nullptr);
}