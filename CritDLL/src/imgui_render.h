#pragma once

#include <functional>
#include "imgui.h"
#include "imgui_internal.h"

//inline std::vector<std::function<void(ImDrawList*)>> ImGuiRenderCallbacks;
inline ImFont* text_font;
void OnRenderImGui(ImDrawList* draw);
