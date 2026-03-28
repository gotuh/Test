#pragma once

#include "jni.h"
#include "imgui.h"

#include "../Crit/src/modules/pot_counter_settings.h"

// Module that counts pots thrown by enemy and player and shows the diff 
//
// Currently checks pot count for enemy by checking pot spawn point which isn't consistent. 
// There could be a case where the player and enemy are close and potting at the same time,
// This might cause an innaccurate counting. 
//
// This can be fixed by checking the position multiple times and getting the velocity, 
// then using that velocity to create a vector pointing towards the thrower.
namespace PotCounter
{
	inline int pot_diff = 0;

	void Update(JNIEnv* env);
	void DrawCount(ImDrawList* draw);
}
