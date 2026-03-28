#include "pch.h"
#include "helpers.h"

#include "jvm.h"
#include "main.h"

namespace MC
{
	jclass findclass(JNIEnv* env, const char* cls_name)
	{
		jclass thread_clazz = env->FindClass("java/lang/Thread");
		static jmethodID curthread_mid = env->GetStaticMethodID(thread_clazz, "currentThread", "()Ljava/lang/Thread;");
		jobject thread = env->CallStaticObjectMethod(thread_clazz, curthread_mid);
		jmethodID threadgroup_mid = env->GetMethodID(thread_clazz, "getThreadGroup", "()Ljava/lang/ThreadGroup;");
		jclass threadgroup_clazz = env->FindClass("java/lang/ThreadGroup");
		jobject threadgroup_obj = env->CallObjectMethod(thread, threadgroup_mid);
		jmethodID groupactivecount_mid = env->GetMethodID(threadgroup_clazz, "activeCount", "()I");
		jfieldID count_fid = env->GetFieldID(threadgroup_clazz, "nthreads", "I");
		jint activeCount = env->GetIntField(threadgroup_obj, count_fid);
		jobjectArray arrayD = env->NewObjectArray(activeCount, thread_clazz, NULL);
		jmethodID enumerate_mid = env->GetMethodID(threadgroup_clazz, "enumerate", "([Ljava/lang/Thread;)I");
		jint enumerate = env->CallIntMethod(threadgroup_obj, enumerate_mid, arrayD);
		jmethodID mid_getname = env->GetMethodID(thread_clazz, "getName", "()Ljava/lang/String;");
		jobject array_elements = env->GetObjectArrayElement(arrayD, 0);
		jmethodID threadclassloader = env->GetMethodID(thread_clazz, "getContextClassLoader", "()Ljava/lang/ClassLoader;");
		if (threadclassloader != 0)
		{
			auto class_loader = env->CallObjectMethod(array_elements, threadclassloader);
			jclass launch_clazz = env->FindClass("net/minecraft/launchwrapper/Launch");
			if (!launch_clazz) env->ExceptionClear();
			jclass class_loader_class = env->GetObjectClass(class_loader);
			jmethodID find_class_id = env->GetMethodID(class_loader_class, "findClass", "(Ljava/lang/String;)Ljava/lang/Class;");

			if (launch_clazz) env->DeleteLocalRef(launch_clazz);
			jstring name = env->NewStringUTF(cls_name);

			jclass res = (jclass)env->CallObjectMethod(class_loader, find_class_id, name);
			if (!res) env->ExceptionClear();

			env->DeleteLocalRef(name);
			env->DeleteLocalRef(class_loader_class);
			env->DeleteLocalRef(array_elements);
			env->DeleteLocalRef(thread_clazz);
			env->DeleteLocalRef(thread);
			env->DeleteLocalRef(threadgroup_clazz);
			env->DeleteLocalRef(threadgroup_obj);
			env->DeleteLocalRef(arrayD);

			return res;
		}

		env->DeleteLocalRef(array_elements);
		env->DeleteLocalRef(thread_clazz);
		env->DeleteLocalRef(thread);
		env->DeleteLocalRef(threadgroup_clazz);
		env->DeleteLocalRef(arrayD);
		env->DeleteLocalRef(threadgroup_obj);

		return env->FindClass(cls_name);
	}

	std::string jstring2string(jstring j_str, JNIEnv* env)
	{
		if (!j_str)
			return "";

		const char* name = env->GetStringUTFChars(j_str, nullptr);
		std::string res = name;
		env->ReleaseStringUTFChars(j_str, name);
		return res;
	}

	static std::string GetFieldValue(JNIEnv* env, jobject obj, jfieldID fid, std::string sig)
	{
		if (sig.length() == 1)
		{
			switch (sig[0])
			{
			case 'F':
				return std::to_string(env->GetFloatField(obj, fid));
			case 'I':
				return std::to_string(env->GetIntField(obj, fid));
			case 'Z':
				return std::to_string(env->GetBooleanField(obj, fid));
			case 'D':
				return std::to_string(env->GetDoubleField(obj, fid));
			default:
				//return std::to_string((void*)env->GetObjectField(obj, fid));
				return "????";
			}
		}
		else
		{
			if (sig == "Ljava/lang/String;")
			{
				jstring jstrobj = (jstring)env->GetObjectField(obj, fid);
				std::string value = jstring2string(jstrobj, env);
				env->DeleteLocalRef(jstrobj);
				return value;
			}

			/*else if (recursive)
			{
				jobject field_obj = env->GetObjectField(obj, fid);
				if (!field_obj)
					return "invalid";

				jclass klass = env->GetObjectClass(field_obj);

				loop_through_class(klass, env, field_obj);

				env->DeleteLocalRef(klass);
				env->DeleteLocalRef(field_obj);
			}*/
		}

		return {"-"};
	}
	
	static std::string GetMethodValue(JNIEnv* env, jobject obj, jmethodID mid, std::string sig, bool recursive = false)
	{
		// no arg function
		if (sig.size() == 3)
		{
			switch (sig.back())
			{
			case 'F':
				std::cout << sig << std::endl;
				return "Float:" + std::to_string(env->CallFloatMethod(obj, mid));
			case 'I':
				return "Int:" + std::to_string(env->CallIntMethod(obj, mid));
			case 'Z':
				return "Bool:" + std::to_string(env->CallBooleanMethod(obj, mid));
			case 'D':
				return "Double:" + std::to_string(env->CallDoubleMethod(obj, mid));
			default:
				//return std::to_string((void*)env->GetObjectField(obj, mid));
				return "????";
			}
		}
		else
		{
			if (sig == "()Ljava/lang/String;")
			{
				jstring jstrobj = (jstring)env->CallObjectMethod(obj, mid);
				std::string value = jstring2string(jstrobj, env);
				env->DeleteLocalRef(jstrobj);
				return value;
			}

			else if (recursive)
			{
				if (sig.find("()") == std::string::npos)
					return "has args";

				jobject method_obj = env->CallObjectMethod(obj, mid);
				if (!method_obj)
					return "invalid";

				method_obj = env->NewGlobalRef(method_obj);

				jclass klass = env->GetObjectClass(method_obj);

				loop_through_class(klass, env, method_obj);

				env->DeleteLocalRef(klass);
				env->DeleteGlobalRef(method_obj);

				return "";
			}
		}
		
		return "-";
	}

	void loop_through_class(const jclass klass, JNIEnv* env, jobject obj)
	{
		if (!jvmti_env)
		{
			STRIKE_ERROR("NO JVMTI");
			return;
		}

		jint methods_count = 0;
		jmethodID* method_ids = nullptr;
		auto err = jvmti_env->GetClassMethods(klass, &methods_count, &method_ids);
		if (err != JVMTI_ERROR_NONE)
			return;

		STRIKE_LOG("METHODS: {}", methods_count);

		for (jint i = 0; i < methods_count; i++)
		{
			jmethodID mid = method_ids[i];
			char* name = nullptr;
			char* sig = nullptr;
			char* g = nullptr;
			jint field_modifiers = 0;

			jvmti_env->GetMethodModifiers(mid, &field_modifiers);
			if (jvmti_env->GetMethodName(mid, &name, &sig, &g) != JVMTI_ERROR_NONE)
				continue;

			const char* actual_sig = JVM::oJVM_GetMethodIxSignatureUTF(env, klass, i);

			if (obj)
			{
				std::string v = GetMethodValue(env, obj, mid, actual_sig);
				STRIKE_LOG("MethodName: {}, sig: {}, Value: {}", JVM::oJVM_GetMethodIxNameUTF(env, klass, i), JVM::oJVM_GetMethodIxSignatureUTF(env, klass, i), v);
			}
			else
				STRIKE_LOG("MethodName: {}, sig: {}, modifiers: {}", name, sig, field_modifiers);

			jvmti_env->Deallocate((unsigned char*)name);
			jvmti_env->Deallocate((unsigned char*)sig);
			jvmti_env->Deallocate((unsigned char*)g);
		}

		jint n = 0;
		jfieldID* ids = nullptr;
		err = jvmti_env->GetClassFields(klass, &n, &ids);
		if (err != JVMTI_ERROR_NONE)
			return;

		STRIKE_LOG("FIELDS: {}", n);

		for (jint i = 0; i < n; i++)
		{
			auto fid = ids[i];

			char* name = nullptr;
			char* sig = nullptr;
			char* g = nullptr;
			jint field_modifiers = 0;

			jvmti_env->GetFieldModifiers(klass, fid, &field_modifiers);
			if (jvmti_env->GetFieldName(klass, fid, &name, &sig, &g) != JVMTI_ERROR_NONE)
				continue;

			if (obj)
			{
				std::string v = GetFieldValue(env, obj, fid, sig);
				STRIKE_LOG("FieldName: {}, sig: {}, modifiers: {}. Value: {}", name, sig, field_modifiers, v);
			}
			else
				STRIKE_LOG("FieldName: {}, sig: {}, modifiers: {}", name, sig, field_modifiers);

			jvmti_env->Deallocate((unsigned char*)name);
			jvmti_env->Deallocate((unsigned char*)sig);
			jvmti_env->Deallocate((unsigned char*)g);

		}

		jvmti_env->Deallocate((unsigned char*)ids);
	}

}
