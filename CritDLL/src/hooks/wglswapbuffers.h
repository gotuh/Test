#pragma once

namespace Hooks
{
	void SetWGLSwapBuffersHook();
	void WGLSwapBuffersDispose();

	inline bool capture_debug_input = false;
	inline std::atomic<RECT> window_rect;
	inline HWND hwnd;
}
