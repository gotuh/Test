#pragma once

#define IMGUI_DEFINE_MATH_OPERATORS
#include "imgui.h"
#include "imgui_internal.h"

#include <string_view>

namespace UI
{
	enum center_text_flags
	{
		TEXT_LEFT = 1 << 1,
		TEXT_MIDDLEX = 1 << 2,
		TEXT_MIDDLEY = 1 << 3,
		TEXT_RIGHT = 1 << 4,
		TEXT_TOP = 1 << 5,
		TEXT_BOTTOM = 1 << 6,
		TEXT_MIDDLE = TEXT_MIDDLEX | TEXT_MIDDLEY
	};

	void KeybindButton(int& key);

	bool CheckboxSwitch(const char* label, bool* v);
	bool SliderInt(const char* label, int* v, int v_min, int v_max, const char* format = "%d");
	bool SliderFloat(const char* label, float* v, float v_min, float v_max, const char* format = "%.1f");
	bool SliderDouble(const char* label, double* v, double v_min, double v_max, const char* format = "%.1f");
	bool SliderScalar(const char* label, void* v, void* v_min, void* v_max, const char* format, ImGuiDataType data_type);
	bool SideButton(const char* label, bool active);
	void BeginGroup(const char* label, ImVec2 size = {0, 0});

	///
	/// Simple wrapper for centering a multiline text inside a box on the X-axis
	///
	/// @param txt string separated by newline characters \n
	/// @param col text color
	/// @param flags specify the position of the text
	///
	void CenterTextMulti(const ImVec4& col = { 1,1,1,1 }, std::string_view txt = "sample text \n second line", center_text_flags flags = TEXT_MIDDLE);

	// simple wrapper for centering a single line of text inside a box on the X axis
	template<typename ...Args>
	void CenterTextX(const ImVec4& col = { 1,1,1,1 }, const char* txt = "sample text", Args&& ...args)
	{
		ImGui::SetCursorPosX(ImGui::GetWindowSize().x / 2.f - ImGui::CalcTextSize(txt).x / 2.f);
		ImGui::TextColored(col, txt, args...);
	}
}