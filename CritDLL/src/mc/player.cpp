#include "pch.h"
#include "player.h"

#include "helpers.h"
#include "main.h"

namespace Player
{

	Vec3d GetPosition(jobject player, JNIEnv* env)
	{
		// player class for field ids
		jclass player_cls = env->GetObjectClass(player);

		if (!player_cls)
			return {};

		jfieldID x_fid = env->GetFieldID(player_cls, "posX", "D");
		if (!x_fid)
		{
			env->ExceptionClear();
			static bool once = false;
			if (!once) { STRIKE_ERROR("[Player] Field 'posX' not found - trying SRG 'field_70165_t'"); once = true; }
			x_fid = env->GetFieldID(player_cls, "field_70165_t", "D");
			if (!x_fid)
			{
				env->ExceptionClear();
				static bool once2 = false;
				if (!once2) { STRIKE_ERROR("[Player] SRG posX also not found!"); once2 = true; }
				env->DeleteLocalRef(player_cls);
				return {};
			}
		}

		jfieldID y_fid = env->GetFieldID(player_cls, "posY", "D");
		if (!y_fid) { env->ExceptionClear(); y_fid = env->GetFieldID(player_cls, "field_70163_u", "D"); }
		if (!y_fid) { env->ExceptionClear(); env->DeleteLocalRef(player_cls); return {}; }

		jfieldID z_fid = env->GetFieldID(player_cls, "posZ", "D");
		if (!z_fid) { env->ExceptionClear(); z_fid = env->GetFieldID(player_cls, "field_70161_v", "D"); }
		if (!z_fid) { env->ExceptionClear(); env->DeleteLocalRef(player_cls); return {}; }

		env->DeleteLocalRef(player_cls);

		return Vec3d{
			env->GetDoubleField(player, x_fid),
			env->GetDoubleField(player, y_fid),
			env->GetDoubleField(player, z_fid)
		};
	}
	
	Vec3d GetPositionLastTick(jobject player, JNIEnv* env)
	{
		jclass player_cls = env->GetObjectClass(player);

		if (!player_cls)
			return {};

		jfieldID x_fid = env->GetFieldID(player_cls, "lastTickPosX", "D");
		if (!x_fid) { env->ExceptionClear(); x_fid = env->GetFieldID(player_cls, "field_70142_S", "D"); }
		if (!x_fid) { env->ExceptionClear(); env->DeleteLocalRef(player_cls); return {}; }

		jfieldID y_fid = env->GetFieldID(player_cls, "lastTickPosY", "D");
		if (!y_fid) { env->ExceptionClear(); y_fid = env->GetFieldID(player_cls, "field_70137_T", "D"); }
		if (!y_fid) { env->ExceptionClear(); env->DeleteLocalRef(player_cls); return {}; }

		jfieldID z_fid = env->GetFieldID(player_cls, "lastTickPosZ", "D");
		if (!z_fid) { env->ExceptionClear(); z_fid = env->GetFieldID(player_cls, "field_70136_U", "D"); }
		if (!z_fid) { env->ExceptionClear(); env->DeleteLocalRef(player_cls); return {}; }

		env->DeleteLocalRef(player_cls);

		return Vec3d{
			env->GetDoubleField(player, x_fid),
			env->GetDoubleField(player, y_fid),
			env->GetDoubleField(player, z_fid)
		};
	}

	//template <typename T>
	//static T GetField(jobject obj, JNIEnv* env, const char* name, const char* sig)
	//{
	//	jclass obj_cls = env->GetObjectClass(obj);

	//	if (!obj_cls)
	//		return {};

	//	//static std::unordered_map<const char*, jfieldID> chached_fids{};

	//	jfieldID fid = env->GetFieldID(obj_cls, name, sig);

	//	if (!fid)
	//		return {};
	//}

	float GetYaw(jobject player, JNIEnv* env)
	{
		jclass player_cls = env->GetObjectClass(player);

		jfieldID yaw_fid = env->GetFieldID(player_cls, "rotationYaw", "F");
		if (!yaw_fid)
		{
			env->ExceptionClear();
			static bool once = false;
			if (!once) { STRIKE_ERROR("[Player] 'rotationYaw' not found - trying SRG 'field_70177_z'"); once = true; }
			yaw_fid = env->GetFieldID(player_cls, "field_70177_z", "F");
			if (!yaw_fid) { env->ExceptionClear(); env->DeleteLocalRef(player_cls); return 0.f; }
		}

		env->DeleteLocalRef(player_cls);

		return env->GetFloatField(player, yaw_fid);
	}

	float GetPitch(jobject player, JNIEnv* env)
	{
		jclass player_cls = env->GetObjectClass(player);

		jfieldID pitch_fid = env->GetFieldID(player_cls, "rotationPitch", "F");
		if (!pitch_fid)
		{
			env->ExceptionClear();
			static bool once = false;
			if (!once) { STRIKE_ERROR("[Player] 'rotationPitch' not found - trying SRG 'field_70125_A'"); once = true; }
			pitch_fid = env->GetFieldID(player_cls, "field_70125_A", "F");
			if (!pitch_fid) { env->ExceptionClear(); env->DeleteLocalRef(player_cls); return 0.f; }
		}

		env->DeleteLocalRef(player_cls);

		return env->GetFloatField(player, pitch_fid);
	}

	int GetHurtTime(jobject player, JNIEnv* env)
	{
		jclass player_cls = env->GetObjectClass(player);

		jfieldID hurttime_fid = env->GetFieldID(player_cls, "hurtTime", "I");
		if (!hurttime_fid)
		{
			env->ExceptionClear();
			hurttime_fid = env->GetFieldID(player_cls, "field_70737_aN", "I");
			if (!hurttime_fid) { env->ExceptionClear(); env->DeleteLocalRef(player_cls); return 0; }
		}

		env->DeleteLocalRef(player_cls);

		return env->GetIntField(player, hurttime_fid);
	}

	bool IsSprinting(jobject player, JNIEnv* env)
	{
		jclass player_cls = env->GetObjectClass(player);

		jmethodID is_sprinting_mid = env->GetMethodID(player_cls, "isSprinting", "()Z");
		if (!is_sprinting_mid)
		{
			env->DeleteLocalRef(player_cls);
			return 0.f;
		}

		env->DeleteLocalRef(player_cls);

		return env->CallBooleanMethod(player, is_sprinting_mid);
	}

	bool IsInvisible(jobject player, JNIEnv* env)
	{
		jclass player_cls = env->GetObjectClass(player);

		jmethodID is_invisible_mid = env->GetMethodID(player_cls, "isInvisible", "()Z");
		if (!is_invisible_mid)
		{
			env->DeleteLocalRef(player_cls);
			return 0.f;
		}

		env->DeleteLocalRef(player_cls);

		return env->CallBooleanMethod(player, is_invisible_mid);
	}

	std::string GetSlotAt(jobject player, int slot, JNIEnv* env)
	{
		env->PushLocalFrame(10);

		jclass player_cls = env->GetObjectClass(player);
		jfieldID inv_fid = env->GetFieldID(player_cls, "inventory", "Lnet/minecraft/entity/player/InventoryPlayer;");
		jobject inventory = env->GetObjectField(player, inv_fid);
		jclass inventory_class = env->GetObjectClass(inventory);

		jmethodID get_slot = env->GetMethodID(inventory_class, "getStackInSlot", "(I)Lnet/minecraft/item/ItemStack;");
		jobject item_stack = env->CallObjectMethod(inventory, get_slot, slot);
		if (!item_stack)
		{
			env->PopLocalFrame(nullptr);
			return {};
		}

		jclass stack_cls = env->GetObjectClass(item_stack);
		jmethodID display_name = env->GetMethodID(stack_cls, "getDisplayName", "()Ljava/lang/String;");

		jstring s = (jstring)env->CallObjectMethod(item_stack, display_name);
		
		std::string res = MC::jstring2string(s, env);
		env->PopLocalFrame(nullptr);

		return res;

		//jclass item_stack_cls = env->GetObjectClass(item_stack);
		//jfieldID get_item = env->GetFieldID(item_stack_cls, "theItem", "Lnet/minecraft/item/Item;");

		//jobject item = env->GetObjectField(item_stack, get_item);
		//jclass item_class = env->GetObjectClass(item);

		//jmethodID get_id_mid = env->GetStaticMethodID(item_class, "getIdFromItem", "(Lnet/minecraft/item/Item;)I");
		//jint id = env->CallStaticIntMethod(item_class, get_id_mid, item);

		////MC::loop_through_class(item_class, env, item);

		//env->PopLocalFrame(nullptr);

		//return id;
	}

	std::string GetHeldItemName(jobject player, JNIEnv* env)
	{
		jclass klass = env->GetObjectClass(player);
		jmethodID held_item = env->GetMethodID(klass, "getHeldItem", "()Lnet/minecraft/item/ItemStack;");
		jobject item = env->CallObjectMethod(player, held_item);

		if (!item)
			return "";

		jclass item_class = env->GetObjectClass(item);
		jmethodID to_string = env->GetMethodID(item_class, "toString", "()Ljava/lang/String;");

		auto itemjstr = (jstring)env->CallObjectMethod(item, to_string);
		std::string item_name = MC::jstring2string(itemjstr, env);

		env->DeleteLocalRef(itemjstr);
		env->DeleteLocalRef(klass);
		env->DeleteLocalRef(item);
		env->DeleteLocalRef(item_class);

		return item_name;
	}

	std::array<std::string, 36> GetInventory(jobject player, JNIEnv* env)
	{
		std::array<std::string, 36> res;

		jclass entityPlayerClass = env->GetObjectClass(player);
	
		jfieldID inventoryField = env->GetFieldID(entityPlayerClass, "inventory", "Lnet/minecraft/entity/player/InventoryPlayer;");
		jobject inventory = env->GetObjectField(player, inventoryField);

		jclass inventoryClass = env->GetObjectClass(inventory);
		jmethodID getStackInSlotMethod = env->GetMethodID(inventoryClass, "getStackInSlot", "(I)Lnet/minecraft/item/ItemStack;");

		for (int i = 0; i < 36; i++)
		{
			jobject itemStack = env->CallObjectMethod(inventory, getStackInSlotMethod, i);

			if (!itemStack)
				continue;

			jclass itemStackClass = env->GetObjectClass(itemStack);
			jmethodID getItemMethod = env->GetMethodID(itemStackClass, "getItem", "()Lnet/minecraft/item/Item;");
			jobject item = env->CallObjectMethod(itemStack, getItemMethod);
			jclass itemClass = env->GetObjectClass(item);

			jstring itemjstr = (jstring)env->CallObjectMethod(item, env->GetMethodID(itemClass, "toString", "()Ljava/lang/String;"));

			std::string name = MC::jstring2string(itemjstr, env);

			env->DeleteLocalRef(itemjstr);

			env->DeleteLocalRef(itemStack);
			env->DeleteLocalRef(item);
			env->DeleteLocalRef(itemStackClass);
		}

		env->DeleteLocalRef(entityPlayerClass);
		env->DeleteLocalRef(inventory);
		env->DeleteLocalRef(inventoryClass);

		return res;
	}

	double GetMotionX(jobject player, JNIEnv* env)
	{
		jclass player_cls = env->GetObjectClass(player);

		static jfieldID motionx_fid = env->GetFieldID(player_cls, "motionX", "D");
		if (!motionx_fid)
		{
			env->DeleteLocalRef(player_cls);
			return 0.f;
		}

		env->DeleteLocalRef(player_cls);

		return env->GetDoubleField(player, motionx_fid);
	}

	double GetMotionY(jobject player, JNIEnv* env)
	{
		jclass player_cls = env->GetObjectClass(player);

		static jfieldID motiony_fid = env->GetFieldID(player_cls, "motionY", "D");
		if (!motiony_fid)
		{
			env->DeleteLocalRef(player_cls);
			return 0.f;
		}

		env->DeleteLocalRef(player_cls);

		return env->GetDoubleField(player, motiony_fid);
	}
	
	double GetMotionZ(jobject player, JNIEnv* env)
	{
		jclass player_cls = env->GetObjectClass(player);

		static jfieldID motionz_fid = env->GetFieldID(player_cls, "motionZ", "D");
		if (!motionz_fid)
		{
			env->DeleteLocalRef(player_cls);
			return 0.f;
		}

		env->DeleteLocalRef(player_cls);

		return env->GetDoubleField(player, motionz_fid);
	}

	bool IsSwingInProgress(jobject player, JNIEnv* env)
	{
		jclass player_cls = env->GetObjectClass(player);

		jfieldID swing_fid = env->GetFieldID(player_cls, "isSwingInProgress", "Z");
		if (!swing_fid)
		{
			env->ExceptionClear();
			static bool once = false;
			if (!once) { STRIKE_ERROR("[Player] 'isSwingInProgress' not found - trying SRG 'field_82175_bq'"); once = true; }
			swing_fid = env->GetFieldID(player_cls, "field_82175_bq", "Z");
			if (!swing_fid) { env->ExceptionClear(); env->DeleteLocalRef(player_cls); return false; }
		}

		env->DeleteLocalRef(player_cls);

		return env->GetBooleanField(player, swing_fid);
	}

}