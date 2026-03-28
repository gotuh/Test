#pragma once

#include <string_view>
#include <d3d9.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#define IMGUI_DEFINE_MATH_OPERATORS
#include "imgui.h"

namespace Font
{
	inline ImFont* normal;
	inline ImFont* bold;
}

inline LPDIRECT3DTEXTURE9 logo_texture = nullptr;

bool WindowCreate();
void WindowRender();
void WindowDestroy();

inline bool is_window_hidden = false;
void WindowHide();
void WindowShow();

bool WindowIsFocused(std::string_view name);
bool WindowIsFocusedByClass(std::string_view name);

HWND GetWindowHandle();

// JPEG format
//LPDIRECT3DTEXTURE9 CreateTextureFromMemory(unsigned char* image_data, int image_data_size);
