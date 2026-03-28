#pragma once

#include "jni.h"
#include "../Crit/src/modules/aim_assist_settings.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "imgui.h"

#include "types.h"

namespace AimAssist
{
	void Init();
	void Close();

	void Update(JNIEnv* env);
	void Draw(ImDrawList* draw);

	inline std::atomic<float> yaw_d = 0.f;

	// Pending mouse delta to be consumed by the raw input hook
	inline std::atomic<long> pending_dx = 0;
	inline std::atomic<long> pending_dy = 0;
}
