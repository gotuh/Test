#pragma once

#include "types.h"
#include "jni.h"

struct PlayerEntity
{
	Vec3d position;
	int hurttime;
	bool invisible;
};

struct PlayerEntityEx : PlayerEntity
{
	Vec3d position_last_tick;
	double motionY;
	bool is_valid;
	bool sprinting;
	bool is_swinging;
	double yaw, pitch;
	std::string held_item;
	std::array<std::string, 9> inventory;
};

struct Entity
{
	Vec3d position;
	int id;
};

struct Projectile : Entity
{
	int ticks_in_air;
};


namespace vars_updater
{
	void UpdatePotions(JNIEnv* env);

	void Update(JNIEnv* env);

	const std::vector<PlayerEntity>& GetPlayers();

	// Get world potions
	const std::vector<Projectile>& GetPotionsInWorld();

	const PlayerEntityEx& GetLocalPlayer();
}