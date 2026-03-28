#include "pch.h"

#include "main.h"
#include "world.h"
#include "mc/mc.h"
#include "helpers.h"

namespace MC
{
	static jclass world_cls = nullptr;
	static jclass entities_cls = nullptr;

	static std::vector<jobject> players;
	static std::vector<jobject> entities;
	
	jclass GetWorldClass(JNIEnv* env)
	{
		if (!world_cls)
			world_cls = (jclass)env->NewGlobalRef(findclass(env, "net.minecraft.client.multiplayer.WorldClient"));

		return world_cls;
	}

	const std::vector<jobject>& GetPlayers(jobject world, JNIEnv* env)
	{
		players.clear();

		jfieldID entities_fid = env->GetFieldID(GetWorldClass(env), "playerEntities", "Ljava/util/List;");
		if (!entities_fid)
		{
			env->ExceptionClear();
			static bool once = false;
			if (!once) { STRIKE_WARN("[World] 'playerEntities' not found - trying SRG 'field_73010_i'"); once = true; }
			entities_fid = env->GetFieldID(GetWorldClass(env), "field_73010_i", "Ljava/util/List;");
			if (!entities_fid) { env->ExceptionClear(); return players; }
		}

		jobject entities = env->GetObjectField(world, entities_fid);
		if (!entities)
		{
			STRIKE_WARN("Entities object not found");
			return players;
		}

		if (!entities_cls)
			entities_cls = (jclass)env->NewGlobalRef(env->GetObjectClass(entities));

		jmethodID to_array_mid = env->GetMethodID(entities_cls, "toArray", "()[Ljava/lang/Object;");

		jobjectArray entityarray = (jobjectArray)env->CallObjectMethod(entities, to_array_mid);

		if (!entityarray)
			return players;

		int size = env->GetArrayLength(entityarray);

		if (size == 0)
		{
			env->DeleteLocalRef(entityarray);
			return players;
		}

		for (int i = 0; i < size; i++)
		{
			jobject entity_obj = env->GetObjectArrayElement(entityarray, i);
			if (!entity_obj)
				continue;

			players.emplace_back(entity_obj);
		}

		env->DeleteLocalRef(entityarray);

		return players;
	}

	const std::vector<jobject>& GetEntities(jobject world, JNIEnv* env)
	{
		entities.clear();

		jmethodID entities_mid = env->GetMethodID(GetWorldClass(env), "getLoadedEntityList", "()Ljava/util/List;");
		if (!entities_mid)
		{
			env->ExceptionClear();
			static bool once = false;
			if (!once) { STRIKE_WARN("[World] 'getLoadedEntityList' not found - trying SRG 'func_72910_y'"); once = true; }
			entities_mid = env->GetMethodID(GetWorldClass(env), "func_72910_y", "()Ljava/util/List;");
			if (!entities_mid)
			{
				env->ExceptionClear();
				STRIKE_WARN("[World] Entities method not found with any name");
				return entities;
			}
		}

		jobject entities_obj = env->CallObjectMethod(world, entities_mid);
		if (!entities_obj)
		{
			STRIKE_WARN("Entities object not found");
			return entities;
		}

		if (!entities_cls)
			entities_cls = (jclass)env->NewGlobalRef(env->GetObjectClass(entities_obj));

		jmethodID to_array_mid = env->GetMethodID(entities_cls, "toArray", "()[Ljava/lang/Object;");

		jobjectArray entityarray = (jobjectArray)env->CallObjectMethod(entities_obj, to_array_mid);

		if (!entityarray)
			return entities;

		int size = env->GetArrayLength(entityarray);

		if (size == 0)
		{
			env->DeleteLocalRef(entityarray);
			return entities;
		}

		for (int i = 0; i < size; i++)
		{
			jobject entity_obj = env->GetObjectArrayElement(entityarray, i);
			if (!entity_obj)
				continue;

			entities.emplace_back(entity_obj);
		}

		env->DeleteLocalRef(entityarray);

		return entities;
	}

	// #TODO: move these 2 functions 

	static bool IsAirBlock(JNIEnv* env, jobject blockobj)
	{
		jclass world = GetWorldClass(env);
		auto mId = env->GetMethodID(world, "isAirBlock", "(Lnet/minecraft/util/BlockPos;)Z");
		if (!mId)
			return false;

		auto res = env->CallBooleanMethod(world, mId, blockobj);
		env->DeleteLocalRef(world);
		return res;
	}

	static Vec3i ToVec3i(jobject vecObj, JNIEnv* env)
	{
		auto posclass = env->GetObjectClass(vecObj);

		static auto xposid = env->GetMethodID(posclass, "getX", "()I");
		if (!xposid) return { -1, 0, 0 };

		static auto yposid = env->GetMethodID(posclass, "getY", "()I");
		static auto zposid = env->GetMethodID(posclass, "getZ", "()I");

		env->DeleteLocalRef(posclass);

		return 
		{
			env->CallIntMethod(vecObj, xposid),
			env->CallIntMethod(vecObj, yposid),
			env->CallIntMethod(vecObj, zposid)
		};
	}

	MC::RAYTRACE_BLOCKS_RESULT RayTraceBlocks(JNIEnv* env, const Vec3d& from, const Vec3d& direction, Vec3i& result, bool stopOnLiquid /*= false*/, int subtractY /*= 2*/)
	{
		jclass world = GetWorldClass(env);
		jmethodID mId = env->GetMethodID(world, "rayTraceBlocks", "(Lnet/minecraft/util/Vec3;Lnet/minecraft/util/Vec3;Z)Lnet/minecraft/util/MovingObjectPosition;");
		if (!mId)
		{
			result = { -1, -1, -1 };
			return RAYTRACE_BLOCKS_RESULT::ERR;
		}

		jmethodID vec3InitMId = env->GetMethodID(GetVec3Class(env), "<init>", "(DDD)V");
		if (!vec3InitMId)
		{
			result = { -1, -1, -1 };
			return RAYTRACE_BLOCKS_RESULT::ERR;
		}

		// create our Vec3 objects
		jobject fromObj = env->NewObject(GetVec3Class(env), vec3InitMId, from.x, from.y, from.z);
		jobject directionObj = env->NewObject(GetVec3Class(env), vec3InitMId, direction.x, direction.y, direction.z);

		// call the rayTraceBlocks function 
		jobject world_obj = GetWorld(env);
		auto movingObjPosObj = env->CallObjectMethod(world_obj, mId, fromObj, directionObj, stopOnLiquid);

		// we don't need these anymore 
		env->DeleteLocalRef(world_obj);
		env->DeleteLocalRef(fromObj);
		env->DeleteLocalRef(directionObj);

		// check if we didn't hit any thing
		if (movingObjPosObj == nullptr)
		{
			result = { -1, -1, -1 };
			return RAYTRACE_BLOCKS_RESULT::NO_HIT;
		}

		bool is_air_block = IsAirBlock(env, movingObjPosObj);
		jclass movingObjPosCls = env->GetObjectClass(movingObjPosObj);

		//auto blockPosMId = env->GetMethodID(movingObjPosCls, "getBlockPos", "()Lnet/minecraft/util/BlockPos;");
		jfieldID block_x_fid = env->GetFieldID(movingObjPosCls, "blockX", "I");
		jfieldID block_y_fid = env->GetFieldID(movingObjPosCls, "blockY", "I");
		jfieldID block_z_fid = env->GetFieldID(movingObjPosCls, "blockZ", "I");

		//auto blockPosObj = env->CallObjectMethod(movingObjPosObj, blockPosMId);
		env->DeleteLocalRef(movingObjPosCls);

		result = 
		{
			env->GetIntField(movingObjPosObj, block_x_fid),
			env->GetIntField(movingObjPosObj, block_y_fid),
			env->GetIntField(movingObjPosObj, block_z_fid),
		};
		//result = ToVec3i(blockPosObj, env);

		//env->DeleteLocalRef(blockPosObj);
		env->DeleteLocalRef(movingObjPosObj);

		if (is_air_block)
			return RAYTRACE_BLOCKS_RESULT::NO_HIT;
		else 
			return RAYTRACE_BLOCKS_RESULT::HIT;
	}

}
