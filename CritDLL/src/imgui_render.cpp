#include "pch.h"
#include "imgui_render.h"
#include "imgui.h"

#include "aim_assist.h"

void OnRenderImGui(ImDrawList* draw)
{
	AimAssist::Draw(draw);
}
