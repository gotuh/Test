#include "pch.h"
#include "vars_updater.h"

#include "mc/helpers.h"
#include "mc/world.h"
#include "mc/player.h"
#include "mc/mc.h"

#include "main.h"

namespace vars_updater
{
	static std::vector<PlayerEntity> Players;
	// Potion entities #TODO later change to all entities mabye
	static std::vector<Projectile> Potions;
	static PlayerEntityEx LocalPlayer;

	void UpdatePotions(JNIEnv* env)
	{
		while (is_running)
		{
			jobject world = MC::GetWorld(env);
			if (!world)
			{
				Sleep(1000);
				continue;
			}

			Potions.clear();

			const std::vector<jobject>& entities = MC::GetEntities(world, env);
			for (jobject entity : entities)
			{
				if (env->IsInstanceOf(entity, MC::GetEntityPotionClass(env)))
				{
					jclass entity_class = env->GetObjectClass(entity);
					jfieldID entity_id = env->GetFieldID(entity_class, "entityId", "I");
					//jfieldID ticks_in_air_id = env->GetFieldID(entity_class, "ticksInAir", "I");
					//jfieldID thrower_name_id = env->GetFieldID(MC::GetEntityThrowable(env), "thrower", "LJava/String;");

					env->DeleteLocalRef(entity_class);

					Projectile e;
					//e.position = Player::GetPosition(entity, env);
					e.id = env->GetIntField(entity, entity_id);
					//e.ticks_in_air = env->GetIntField(entity, ticks_in_air_id);

					Potions.emplace_back(e);
				}

				env->DeleteLocalRef(entity);
			}

			Sleep(1);
		}
	}

	void Update(JNIEnv* env)
	{
		jobject world = MC::GetWorld(env);
		if (!world)
		{
			Sleep(1000);
			return;
		}

		jobject local_player = MC::GetLocalPlayer(env);
		if (!local_player)
		{
			Sleep(1000);
			return;
		}

		{
			LocalPlayer.hurttime = Player::GetHurtTime(local_player, env);
			LocalPlayer.position = Player::GetPosition(local_player, env);
			LocalPlayer.position_last_tick = Player::GetPositionLastTick(local_player, env);
			LocalPlayer.motionY = Player::GetMotionY(local_player, env);
			LocalPlayer.yaw = Player::GetYaw(local_player, env);
			LocalPlayer.pitch = Player::GetPitch(local_player, env);
			LocalPlayer.held_item = Player::GetHeldItemName(local_player, env);
			LocalPlayer.sprinting = Player::IsSprinting(local_player, env);
		LocalPlayer.is_swinging = Player::IsSwingInProgress(local_player, env);
			//if (static bool once = true; once)
			//{
			//	Player::GetSlotAt(local_player, 0, env);
			//	once = false;
			//}
			for (int i = 0; i < 9; i++)
			{
				LocalPlayer.inventory[i] = Player::GetSlotAt(local_player, i, env);
				//std::cout << LocalPlayer.inventory[i] << ' ';
			}
			//std::cout << std::endl;
		}

		{
			// clear it
			Players.clear();

			// collect players
			const std::vector<jobject>& players = MC::GetPlayers(world, env);
			for (jobject player : players)
			{
				if (env->IsSameObject(player, local_player))
					continue;

				PlayerEntity pe;
				pe.hurttime = Player::GetHurtTime(player, env);
				pe.position = Player::GetPosition(player, env);
				pe.invisible = Player::IsInvisible(player, env);
				env->DeleteLocalRef(player);

				Players.emplace_back(pe);
			}

			// collect living entities (mobs, etc.) — skip items and already-collected players
			jclass living_base_cls = MC::GetEntityLivingBaseClass(env);
			jclass item_cls = MC::GetEntityItemClass(env);
			if (living_base_cls)
			{
				const std::vector<jobject>& entities = MC::GetEntities(world, env);
				for (jobject entity : entities)
				{
					if (!env->IsInstanceOf(entity, living_base_cls))
					{
						env->DeleteLocalRef(entity);
						continue;
					}
					if (item_cls && env->IsInstanceOf(entity, item_cls))
					{
						env->DeleteLocalRef(entity);
						continue;
					}
					if (env->IsSameObject(entity, local_player))
					{
						env->DeleteLocalRef(entity);
						continue;
					}

					// skip players already collected above
					bool is_player = false;
					for (jobject p : players)
					{
						if (env->IsSameObject(entity, p))
						{
							is_player = true;
							break;
						}
					}
					if (is_player)
					{
						env->DeleteLocalRef(entity);
						continue;
					}

					PlayerEntity pe;
					pe.hurttime = Player::GetHurtTime(entity, env);
					pe.position = Player::GetPosition(entity, env);
					pe.invisible = Player::IsInvisible(entity, env);
					env->DeleteLocalRef(entity);

					Players.emplace_back(pe);
				}
			}
		}

		env->DeleteLocalRef(local_player);

		{
			Potions.clear();

			const std::vector<jobject>& entities = MC::GetEntities(world, env);
			for (jobject entity : entities)
			{
				if (env->IsInstanceOf(entity, MC::GetEntityPotionClass(env)))
				{
					jclass entity_class = env->GetObjectClass(entity);
					jfieldID entity_id = env->GetFieldID(entity_class, "entityId", "I");
					//jfieldID ticks_in_air_id = env->GetFieldID(entity_class, "ticksInAir", "I");
					//jfieldID thrower_name_id = env->GetFieldID(MC::GetEntityThrowable(env), "thrower", "LJava/String;");

					env->DeleteLocalRef(entity_class);

					Projectile e;
					//e.position = Player::GetPosition(entity, env);
					e.id = env->GetIntField(entity, entity_id);
					//e.ticks_in_air = env->GetIntField(entity, ticks_in_air_id);

					//std::cout << e.id << "\n";
					Potions.emplace_back(e);
				}

				env->DeleteLocalRef(entity);
			}
		}

		env->DeleteLocalRef(world);
	}

	const std::vector<PlayerEntity>& GetPlayers()
	{
		return Players;
	}

	const std::vector<Projectile>& GetPotionsInWorld()
	{
		return Potions;
	}

	const PlayerEntityEx& GetLocalPlayer()
	{
		return LocalPlayer;
	}

}
