#include "pch.h"
#include "mc.h"
#include "helpers.h"

#include "main.h"

namespace MC
{
	//static std::set<JNIEnv*> jni_envs{};
	static jclass mc_cls = nullptr;
	static jclass timer_cls = nullptr;
	static jclass potion_class = nullptr;
	static jclass entity_throwable_class = nullptr;
	static jclass entity_living_base_class = nullptr;
	static jclass entity_item_class = nullptr;
	static jclass vec3_cls = nullptr;
	static jclass vec3i_cls = nullptr;

	jclass GetVec3Class(JNIEnv* env)
	{
		if (!vec3_cls)
			vec3_cls = (jclass)env->NewGlobalRef(findclass(env, "net.minecraft.util.Vec3"));

		return vec3_cls;
	}

	jclass GetVec3iClass(JNIEnv* env)
	{
		if (!vec3_cls)
			vec3_cls = (jclass)env->NewGlobalRef(findclass(env, "net.minecraft.util.Vec3i"));

		return vec3_cls;
	}

	jclass GetMinecraftClass(JNIEnv* env)
	{
		if (!mc_cls)
			mc_cls = (jclass)env->NewGlobalRef(findclass(env, "net.minecraft.client.Minecraft"));

		return mc_cls;
	}

	jclass GetTimerClass(JNIEnv* env)
	{
		if (!timer_cls)
			timer_cls = (jclass)env->NewGlobalRef(findclass(env, "net.minecraft.util.Timer"));

		return timer_cls;
	}

	jclass GetEntityPotionClass(JNIEnv* env)
	{
		if (!potion_class)
			potion_class = (jclass)env->NewGlobalRef(findclass(env, "net.minecraft.entity.projectile.EntityPotion"));

		return potion_class;
	}	

	jclass GetEntityThrowable(JNIEnv* env)
	{
		if (!entity_throwable_class)
			entity_throwable_class = (jclass)env->NewGlobalRef(findclass(env, "net.minecraft.entity.projectile.EntityThrowable"));

		return entity_throwable_class;
	}

	jclass GetEntityLivingBaseClass(JNIEnv* env)
	{
		if (!entity_living_base_class)
			entity_living_base_class = (jclass)env->NewGlobalRef(findclass(env, "net.minecraft.entity.EntityLivingBase"));

		return entity_living_base_class;
	}

	jclass GetEntityItemClass(JNIEnv* env)
	{
		if (!entity_item_class)
			entity_item_class = (jclass)env->NewGlobalRef(findclass(env, "net.minecraft.entity.item.EntityItem"));

		return entity_item_class;
	}

	jobject GetMinecraft(JNIEnv* env)
	{
		jclass mc_cls = GetMinecraftClass(env);
		if (!mc_cls)
		{
			static bool once = false;
			if (!once) { STRIKE_ERROR("[MC] GetMinecraftClass returned null"); once = true; }
			return nullptr;
		}

		jfieldID mc_fid = env->GetStaticFieldID(mc_cls, "theMinecraft", "Lnet/minecraft/client/Minecraft;");
		if (!mc_fid)
		{
			env->ExceptionClear();
			static bool once = false;
			if (!once) { STRIKE_ERROR("[MC] Field 'theMinecraft' not found - trying 'field_71432_P'"); once = true; }
			mc_fid = env->GetStaticFieldID(mc_cls, "field_71432_P", "Lnet/minecraft/client/Minecraft;");
			if (!mc_fid)
			{
				env->ExceptionClear();
				static bool once2 = false;
				if (!once2) { STRIKE_ERROR("[MC] Field 'field_71432_P' also not found. Dumping Minecraft class fields:"); once2 = true; }
				if (jvmti_env)
				{
					jint n = 0; jfieldID* ids = nullptr;
					if (jvmti_env->GetClassFields(mc_cls, &n, &ids) == JVMTI_ERROR_NONE)
					{
						for (jint i = 0; i < n && i < 30; i++)
						{
							char* fname = nullptr; char* fsig = nullptr; char* fg = nullptr;
							if (jvmti_env->GetFieldName(mc_cls, ids[i], &fname, &fsig, &fg) == JVMTI_ERROR_NONE)
							{
								STRIKE_LOG("[MC] Field: {} sig: {}", fname, fsig);
								jvmti_env->Deallocate((unsigned char*)fname);
								jvmti_env->Deallocate((unsigned char*)fsig);
								if (fg) jvmti_env->Deallocate((unsigned char*)fg);
							}
						}
						jvmti_env->Deallocate((unsigned char*)ids);
					}
				}
				return nullptr;
			}
		}

		return env->GetStaticObjectField(mc_cls, mc_fid);
	}

	jobject GetWorld(JNIEnv* env)
	{
		jobject mc = GetMinecraft(env);

		if (!mc)
		{
			return nullptr;
		}

		jfieldID world_fid = env->GetFieldID(mc_cls, "theWorld", "Lnet/minecraft/client/multiplayer/WorldClient;");

		if (!world_fid)
		{
			env->ExceptionClear();
			static bool once = false;
			if (!once) { STRIKE_ERROR("[MC] Field 'theWorld' not found - trying 'field_71441_e'"); once = true; }
			world_fid = env->GetFieldID(mc_cls, "field_71441_e", "Lnet/minecraft/client/multiplayer/WorldClient;");
			if (!world_fid)
			{
				env->ExceptionClear();
				static bool once2 = false;
				if (!once2) { STRIKE_ERROR("[MC] 'field_71441_e' also not found for world"); once2 = true; }
				env->DeleteLocalRef(mc);
				return nullptr;
			}
		}

		jobject res = env->GetObjectField(mc, world_fid);
		env->DeleteLocalRef(mc);
		return res;
	}

	jobject GetLocalPlayer(JNIEnv* env)
	{
		jobject mc = GetMinecraft(env);

		if (!mc)
		{
			return nullptr;
		}

		// Try MCP name first, then SRG name, then alternative class signatures
		jfieldID player_fid = env->GetFieldID(mc_cls, "thePlayer", "Lnet/minecraft/client/entity/EntityClientPlayerMP;");
		if (!player_fid)
		{
			env->ExceptionClear();
			// 1.8.x uses EntityPlayerSP
			player_fid = env->GetFieldID(mc_cls, "thePlayer", "Lnet/minecraft/client/entity/EntityPlayerSP;");
		}
		if (!player_fid)
		{
			env->ExceptionClear();
			// Try SRG field name with EntityPlayerSP
			player_fid = env->GetFieldID(mc_cls, "field_71439_g", "Lnet/minecraft/client/entity/EntityPlayerSP;");
		}
		if (!player_fid)
		{
			env->ExceptionClear();
			// Try SRG field name with EntityClientPlayerMP (1.7)
			player_fid = env->GetFieldID(mc_cls, "field_71439_g", "Lnet/minecraft/client/entity/EntityClientPlayerMP;");
		}
		if (!player_fid)
		{
			env->ExceptionClear();
			static bool once = false;
			if (!once)
			{
				STRIKE_ERROR("[MC] Could not find player field with any known name/signature. Dumping Minecraft class fields:");
				once = true;
				if (jvmti_env)
				{
					jint n = 0; jfieldID* ids = nullptr;
					if (jvmti_env->GetClassFields(mc_cls, &n, &ids) == JVMTI_ERROR_NONE)
					{
						for (jint i = 0; i < n && i < 50; i++)
						{
							char* fname = nullptr; char* fsig = nullptr; char* fg = nullptr;
							if (jvmti_env->GetFieldName(mc_cls, ids[i], &fname, &fsig, &fg) == JVMTI_ERROR_NONE)
							{
								STRIKE_LOG("[MC] Field: {} sig: {}", fname, fsig);
								jvmti_env->Deallocate((unsigned char*)fname);
								jvmti_env->Deallocate((unsigned char*)fsig);
								if (fg) jvmti_env->Deallocate((unsigned char*)fg);
							}
						}
						jvmti_env->Deallocate((unsigned char*)ids);
					}
				}
			}
			env->DeleteLocalRef(mc);
			return nullptr;
		}

		jobject res = env->GetObjectField(mc, player_fid);
		env->DeleteLocalRef(mc);
		return res;
	}

	MOUSE_OVER GetMouseOverType(JNIEnv* env)
	{
		jobject mc = GetMinecraft(env);

		jfieldID fid = env->GetFieldID(GetMinecraftClass(env), "objectMouseOver", "Lnet/minecraft/util/MovingObjectPosition;");
		jobject res = nullptr;

		if (fid != nullptr)
			res = env->GetObjectField(mc, fid);

		env->DeleteLocalRef(mc);
		
		if (!res)
		{
			return MOUSE_OVER::AIR;
		}

		jclass res_cls = env->GetObjectClass(res);
		jmethodID to_str_mid = env->GetMethodID(res_cls, "toString", "()Ljava/lang/String;");
		if (!to_str_mid)
		{
			env->DeleteLocalRef(res_cls);
			return MOUSE_OVER::AIR;
		}

		jstring jstr = (jstring)(env->CallObjectMethod(res, to_str_mid));

		std::string str = jstring2string(jstr, env);

		env->DeleteLocalRef(res_cls);
		env->DeleteLocalRef(jstr);

		size_t pos_start = str.find("type=") + 5;
		if (pos_start == std::string::npos)
			return MOUSE_OVER::AIR;
		size_t pos_end = str.find(',', pos_start);
		std::string type_str = str.substr(pos_start, pos_end - pos_start);

		if (type_str == "BLOCK")
			return MOUSE_OVER::BLOCK;
		else 
			return MOUSE_OVER::AIR;
	}

	float GetRenderPartialTick(JNIEnv* env)
	{
		jobject mc = GetMinecraft(env);
		if (!mc)
			return 1.f;

		jfieldID fid = env->GetFieldID(GetMinecraftClass(env), "timer", "Lnet/minecraft/util/Timer;");

		if (!fid)
		{
			env->DeleteLocalRef(mc);
			return 1.f;
		}

		jobject timer_obj = env->GetObjectField(mc, fid);
		env->DeleteLocalRef(mc);

		if (!timer_obj)
			return 1.f;

		jfieldID fId = env->GetFieldID(GetTimerClass(env), "renderPartialTicks", "F");

		if (!fId)
		{
			env->DeleteLocalRef(timer_obj);
			return 1;
		}

		float res = env->GetFloatField(timer_obj, fId);
		env->DeleteLocalRef(timer_obj);
		return res;
	}

	float GetPartialTick(JNIEnv* env)
	{
		jobject mc = GetMinecraft(env);
		if (!mc)
			return 1.f;

		jfieldID fid = env->GetFieldID(GetMinecraftClass(env), "timer", "Lnet/minecraft/util/Timer;");

		if (!fid)
		{
			env->DeleteLocalRef(mc);
			return 1.f;
		}

		jobject timer_obj = env->GetObjectField(mc, fid);
		env->DeleteLocalRef(mc);

		if (!timer_obj)
			return 1.f;

		jfieldID fId = env->GetFieldID(GetTimerClass(env), "elapsedPartialTicks", "F");

		if (!fId)
		{
			env->DeleteLocalRef(timer_obj);
			return 1;
		}

		float res = env->GetFloatField(timer_obj, fId);
		env->DeleteLocalRef(timer_obj);
		return res;
	}

	bool IsInInventory(JNIEnv* env)
	{
		jobject mc = GetMinecraft(env);
		jfieldID fId = env->GetFieldID(GetMinecraftClass(env),"currentScreen", "Lnet/minecraft/client/gui/GuiScreen;");
		if (!fId)
		{
			env->DeleteLocalRef(mc);
			return false;
		}

		jobject obj = env->GetObjectField(mc, fId);
		bool res = obj != nullptr;
		env->DeleteLocalRef(obj);
		env->DeleteLocalRef(mc);

		return res;
	}

	void Clean(JNIEnv* env)
	{
		if (mc_cls)
			env->DeleteGlobalRef(mc_cls);
		if (timer_cls)
			env->DeleteGlobalRef(timer_cls);
		if (potion_class)
			env->DeleteGlobalRef(potion_class);	
		if (entity_throwable_class)
			env->DeleteGlobalRef(entity_throwable_class);
		if (entity_living_base_class)
			env->DeleteGlobalRef(entity_living_base_class);
		if (entity_item_class)
			env->DeleteGlobalRef(entity_item_class);
	}

}
