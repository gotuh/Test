#pragma once

#define IMGUI_DEFINE_MATH_OPERATORS
#include "imgui.h"

namespace UI
{
	// global ui settings 
	namespace Settings
	{
		inline ImVec4 main_col = { 0.16f, 0.49f, 0.88f, 1.f };
		inline ImU32 main_col_u32 = 0;
		inline float lerp_speed = 10.f;
	}

	// main ui
	void ShowUI();

	void DLLInjectMenu();
}
