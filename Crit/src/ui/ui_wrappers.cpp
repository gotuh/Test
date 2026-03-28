#include "ui_wrappers.h"

#include "ui.h"
#include "window.h"

#include "keys.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <algorithm>

#include <iostream>
#include <unordered_map>

namespace UI
{
	
	// random variables that are used for creating smooth animations
	struct WidgetState
	{
		bool first = true;
		ImRect end{};
		ImU32 color_u32;
		ImVec4 color_v4;
		ImVec4 text_color_v4;
		float x;
		bool hovered = false;
	};

static std::unordered_map<std::string, WidgetState> widget_states;

void KeybindButton(int& key)
{
	int keys_size = IM_ARRAYSIZE(keys);
	char name[18];
	strncpy_s(name, keys[std::clamp(key, 0, keys_size)], 18);
	static bool binding = false;

	if (binding)
	{
		ImGui::Button("[...]");

		for (int i = 0; i < keys_size; i++)
		{
			if (GetAsyncKeyState(i) & 0x8000)
			{
				if (i == VK_ESCAPE)
					key = 0;
				else
					key = i;

				strncpy_s(name, keys[std::clamp(key, 0, keys_size)], 18);

				binding = false;

				break;
			}
		}
	}
	else
	{
		if (ImGui::Button(name))
			binding = true;
	}
}

bool CheckboxSwitch(const char* label, bool* v)
{
	ImGuiContext& g = *GImGui;
	ImVec2 p = ImGui::GetCursorScreenPos() + ImVec2{4.f, 2.f};
	ImDrawList* draw_list = ImGui::GetWindowDrawList();

	float switch_width = 32.0f;
	float switch_height = 10.0f;
	float circle_radius = switch_height * 0.9f;
	
	// on & off positions & colors
	ImVec2 switch_min = p;
	ImVec2 switch_max = ImVec2(p.x + switch_width, p.y + switch_height);
	ImVec4 bg_color = *v ? Settings::main_col : g.Style.Colors[ImGuiCol_FrameBg];

	WidgetState& state = widget_states[label];
	state.color_v4 = ImLerp(state.color_v4, bg_color, Settings::lerp_speed * g.IO.DeltaTime);
	state.color_u32 = ImGui::ColorConvertFloat4ToU32(state.color_v4);

	draw_list->AddRectFilled(switch_min, switch_max, state.color_u32, switch_height * 0.5f);

	float knob_x = *v ? (p.x + switch_width - circle_radius + 2) : (p.x + circle_radius - 2); 
	state.x = ImLerp(state.x, knob_x, Settings::lerp_speed * g.IO.DeltaTime);
	ImVec2 knob_center = ImVec2(state.x, p.y + circle_radius / 2);

	draw_list->AddCircleFilled(knob_center, circle_radius - 1.0f, IM_COL32(50, 50, 50, 255));

	bool is_pressed = false;
	ImGui::InvisibleButton(label, ImVec2(switch_width, switch_height));
	if (ImGui::IsItemClicked())
	{
		*v = !(*v);
		is_pressed = true;
	}

	ImGui::SameLine();
	ImGui::Text(label);

	return is_pressed;
}

bool SliderInt(const char* label, int* v, int v_min, int v_max, const char* format)
{
	return SliderScalar(label, v, &v_min, &v_max, format, ImGuiDataType_S32);
}

bool SliderFloat(const char* label, float* v, float v_min, float v_max, const char* format)
{
	return SliderScalar(label, v, &v_min, &v_max, format, ImGuiDataType_Float);
}

bool SliderDouble(const char* label, double* v, double v_min, double v_max, const char* format)
{
	return SliderScalar(label, v, &v_min, &v_max, format, ImGuiDataType_Double);
}

bool SliderScalar(const char* label, void* v, void* v_min, void* v_max, const char* format, ImGuiDataType data_type)
{
	using namespace ImGui;

	ImGuiWindow* window = GetCurrentWindow();
	if (window->SkipItems)
		return false;

	ImGuiContext& g = *GImGui;
	const ImGuiStyle& style = g.Style;
	const ImGuiID id = window->GetID(label);
	const float w = CalcItemWidth() - 25.f;

	ImGui::Text(label);
	ImGui::SameLine();
	ImGui::SetCursorPosX(ImMax(ImGui::GetCursorPosX(), w / 3));

	ImVec2 label_size = CalcTextSize(label, NULL, true);
	label_size.y -= 5;
	ImRect frame_bb(window->DC.CursorPos, window->DC.CursorPos + ImVec2(w, label_size.y + style.FramePadding.y * 2.0f));
	ImRect total_bb(frame_bb.Min, frame_bb.Max + ImVec2(label_size.x > 0.0f ? style.ItemInnerSpacing.x + label_size.x : 0.0f, 0.0f));
	ImGuiSliderFlags flags = ImGuiSliderFlags_None;

	const bool temp_input_allowed = (flags & ImGuiSliderFlags_NoInput) == 0;
	ItemSize(total_bb, style.FramePadding.y);
	if (!ItemAdd(total_bb, id, &frame_bb, temp_input_allowed ? ImGuiItemFlags_Inputable : 0))
		return false;

	// Default format string when passing NULL
	if (format == NULL)
		format = DataTypeGetInfo(data_type)->PrintFmt;

	const bool hovered = ItemHoverable(frame_bb, id, g.LastItemData.InFlags);
	bool temp_input_is_active = temp_input_allowed && TempInputIsActive(id);
	if (!temp_input_is_active)
	{
		// Double-clicking on Slider turns it into an input box
		const bool clicked = hovered && IsMouseClicked(0, ImGuiInputFlags_None, id);
		const bool double_clicked = hovered && IsMouseDoubleClicked(0);
		const bool make_active = (clicked || g.NavActivateId == id);
		if (make_active && clicked)
			SetKeyOwner(ImGuiKey_MouseLeft, id);
		if (make_active && temp_input_allowed)
			if (double_clicked || (g.NavActivateId == id && (g.NavActivateFlags & ImGuiActivateFlags_PreferInput)))
				temp_input_is_active = true;

		if (make_active && !temp_input_is_active)
		{
			SetActiveID(id, window);
			SetFocusID(id, window);
			FocusWindow(window);
			g.ActiveIdUsingNavDirMask |= (1 << ImGuiDir_Left) | (1 << ImGuiDir_Right);
		}
	}

	if (temp_input_is_active)
	{
		// Only clamp CTRL+Click input when ImGuiSliderFlags_AlwaysClamp is set
		const bool is_clamp_input = (flags & ImGuiSliderFlags_AlwaysClamp) != 0;
		return TempInputScalar(frame_bb, id, label, data_type, v, format, is_clamp_input ? &v_min : NULL, is_clamp_input ? &v_max : NULL);
	}

	// Draw frame
	const ImU32 frame_col = GetColorU32(g.ActiveId == id ? ImGuiCol_FrameBgActive : hovered ? ImGuiCol_FrameBgHovered : ImGuiCol_FrameBg);

	// Slider behavior
	WidgetState& state = widget_states[label];
	ImRect& grab_bb_old = state.end;
	ImRect grab_bb;
	const bool value_changed = SliderBehavior({ frame_bb.Min, frame_bb.Max - ImVec2{1, 0} }, id, data_type, v, v_min, v_max, format, flags, &grab_bb);
	if (value_changed)
		MarkItemEdited(id);

	if (state.first)
	{
		grab_bb_old.Min = grab_bb.Min;
		state.first = false;
	}
	else
		grab_bb_old.Min = ImLerp(grab_bb_old.Min, grab_bb.Min, Settings::lerp_speed * g.IO.DeltaTime);

	ImU32 main_col_u32 = ImGui::ColorConvertFloat4ToU32(style.Colors[ImGuiCol_FrameBg]);
	ImU32 main_col_darker_u32 = ImGui::ColorConvertFloat4ToU32(style.Colors[ImGuiCol_FrameBg] - ImVec4{0.14f, 0.14f, 0.14f, 0.f});

	window->DrawList->AddRectFilled({ frame_bb.Min.x, frame_bb.Min.y + 4 }, { frame_bb.Max.x - 20, frame_bb.Max.y - 4 }, frame_col, g.Style.FrameRounding);

	window->DrawList->AddRectFilledMultiColor({ frame_bb.Min.x, frame_bb.Min.y + 4 }, { grab_bb_old.Min.x, frame_bb.Max.y - 4 }, 
		main_col_darker_u32, main_col_u32, main_col_u32, main_col_darker_u32);
	window->DrawList->AddCircleFilled({ grab_bb_old.Min.x, grab_bb_old.Min.y + 5.f }, 9.f, IM_COL32(40, 40, 40, 255));

	char value_buf[64];
	const char* value_buf_end = value_buf + DataTypeFormatString(value_buf, IM_ARRAYSIZE(value_buf), data_type, v, format);
	if (g.LogEnabled)
		LogSetNextTextDecoration("{", "}");
	RenderTextClipped(frame_bb.Min, frame_bb.Max, value_buf, value_buf_end, NULL, ImVec2(0.5f, 0.5f));

	IMGUI_TEST_ENGINE_ITEM_INFO(id, label, g.LastItemData.StatusFlags | (temp_input_allowed ? ImGuiItemStatusFlags_Inputable : 0));
	return value_changed;
}

bool SideButton(const char* label, bool active)
{
	ImVec2 size = {ImGui::GetContentRegionAvail().x, 25};
	ImVec2 p = ImGui::GetCursorScreenPos();
	ImDrawList* draw_list = ImGui::GetWindowDrawList();
	ImGuiStyle& style = ImGui::GetStyle();
	ImGuiContext& g = *GImGui;

	ImU32 child_bg_u32 = ImGui::ColorConvertFloat4ToU32(style.Colors[ImGuiCol_ChildBg]);
	ImVec4 text_color = active ? ImVec4{1, 1, 1, 1} : ImVec4{0.4f, 0.4f, 0.4f, 1.f};

	WidgetState& state = widget_states[label];

	ImVec4 main_col_dark = ImLerp(Settings::main_col, style.Colors[ImGuiCol_ChildBg], 0.7f);
	main_col_dark.x -= 0.1f;
	main_col_dark.y -= 0.1f;
	main_col_dark.z -= 0.1f;

	if (active)
	{
		state.color_v4 = ImLerp(state.color_v4, Settings::main_col, Settings::lerp_speed * g.IO.DeltaTime);
		text_color = ImVec4{ 1, 1, 1, 1 };
	}
	else
	{
		state.color_v4 = ImLerp(state.color_v4, g.Style.Colors[ImGuiCol_ChildBg], Settings::lerp_speed * g.IO.DeltaTime);
		text_color = ImVec4{ 0.4f, 0.4f, 0.4f, 1.f };
	}

	if (state.hovered && !active)
	{
		state.color_v4 = ImLerp(state.color_v4, main_col_dark, Settings::lerp_speed * g.IO.DeltaTime);
		text_color = ImVec4{ 0.6f, 0.6f, 0.6f, 1.f };
	}

	state.text_color_v4 = ImLerp(state.text_color_v4, text_color, Settings::lerp_speed * g.IO.DeltaTime);

	state.color_u32 = ImGui::ColorConvertFloat4ToU32(state.color_v4);

	ImGui::SetCursorScreenPos({p.x + style.FramePadding.x, p.y + size.y / 2 - ImGui::CalcTextSize(label).y / 2 });

	bool pressed = false;
	bool hovered = false;

	draw_list->AddRectFilledMultiColor(p, p + size, state.color_u32, child_bg_u32, child_bg_u32, state.color_u32);
	ImGui::TextColored(state.text_color_v4, label);
	pressed = ImGui::IsItemClicked();
	hovered = ImGui::IsItemHovered();

	ImGui::SetCursorScreenPos(p);
	if (ImGui::InvisibleButton(label, size))
		pressed = true;

	state.hovered = hovered || ImGui::IsItemHovered();

	return pressed;
}

void BeginGroup(const char* label, ImVec2 size)
{
	ImDrawList* draw_list = ImGui::GetForegroundDrawList();
	ImGuiStyle& style = ImGui::GetStyle();

	ImVec4 child_bg = style.Colors[ImGuiCol_ChildBg];
	child_bg = { child_bg.x + 0.01f, child_bg.y + 0.01f, child_bg.z + 0.01f, child_bg.w };
	ImU32 child_bg_u32 = ImGui::ColorConvertFloat4ToU32(child_bg);

	ImVec4 main_col_lighter = {Settings::main_col.x + 0.1f, Settings::main_col.y + 0.1f, Settings::main_col.z + 0.1f, Settings::main_col.w};
	ImU32 sep_col_u32 = ImGui::ColorConvertFloat4ToU32({ main_col_lighter });

	ImGui::PushStyleColor(ImGuiCol_ChildBg, { child_bg });
	ImGui::BeginChild(label, size, 0, ImGuiWindowFlags_NoScrollbar);
	ImGui::PopStyleColor();
	ImGui::Spacing();
	ImGui::PushFont(Font::bold);

	ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);
	ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2);
	ImGui::TextColored({ 0.6f, 0.6f, 0.6f, 1.f }, label);
	ImGui::PopFont();

	ImVec2 p = ImGui::GetCursorScreenPos();
	draw_list->AddRectFilledMultiColor({p.x, p.y + 3}, { p.x + ImGui::GetContentRegionAvail().x, p.y + 4 }, sep_col_u32, child_bg_u32, child_bg_u32, sep_col_u32);
	p.y += 15;
	ImGui::SetCursorScreenPos(p);
}

void CenterTextMulti(const ImVec4& col /*= { 1,1,1,1 }*/, std::string_view txt /*= "sample text \n second line"*/, center_text_flags flags /*= TEXT_MIDDLE*/)
{

	std::string str;
	std::vector <std::pair<std::string, float>> lines = {};
	float txtHeight = 0;

	for (size_t i = 0; i < txt.length(); i++)
	{
		const char c = txt[i];
		str += c;
		if (c == '\n' || i == txt.length() - 1)
		{
			auto height = ImGui::CalcTextSize(str.c_str()).y;
			txtHeight += height;
			lines.emplace_back(str.c_str(), height);
			str.clear();
		}
	}

	// render our multi line text
	for (int i = 0; i < lines.size(); i++)
	{
		const auto& [lable, height] = lines[i];

		assert("TEXT_MIDDLEX conflicts with TEXT_LEFT and TEXT_RIGHT " && !(flags & TEXT_MIDDLEX && (flags & TEXT_LEFT || flags & TEXT_RIGHT)));
		assert("TEXT_MIDDLEY conflicts with TEXT_TOP and TEXT_BOTTOM " && !(flags & TEXT_MIDDLEY && (flags & TEXT_TOP || flags & TEXT_BOTTOM)));

		if (flags & TEXT_MIDDLEY)
		{
			auto yDist = ImGui::GetStyle().ItemSpacing.y;
			auto yPosNew = ImGui::GetWindowSize().y / 2.f - height / 2.f;
			auto yPos = ImGui::GetCursorPosY();

			if (i == 0)
				ImGui::SetCursorPosY(yPosNew - txtHeight);

			if (yPos == yPosNew)
				ImGui::SetCursorPosY(yPosNew + yDist);
		}
		if (flags & TEXT_MIDDLEX)
			ImGui::SetCursorPosX(ImGui::GetWindowSize().x / 2.f - ImGui::CalcTextSize(lable.c_str()).x / 2.f);

		ImGui::TextColored(col, lable.c_str());
	}
}

}
