#include "input.h"

#include "configuration.h"

#include "application.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <iostream>
#include <atomic>

namespace Input
{
	static std::atomic_bool mouse_hidden = false;
	static std::atomic<POINT> cursor_pos{};

	bool IsDown(int key)
	{
		return GetAsyncKeyState(key) & 0x8000;
	}

	bool IsPressed(int key)
	{
		return GetAsyncKeyState(key) & 1;
	}

	bool IsCursorHidden()
	{
		return mouse_hidden;
	}

	void SendMouseLeftDown()
	{
		PostMessageA(GetForegroundWindow(), WM_LBUTTONDOWN, MKF_LEFTBUTTONDOWN, LPARAM((cursor_pos.load().x, cursor_pos.load().y)));
	}

	void SendMouseLeftUp()
	{
		PostMessageA(GetForegroundWindow(), WM_LBUTTONUP, 0, LPARAM((cursor_pos.load().x, cursor_pos.load().y)));
	}

	void Update()
	{
		// check for keybind presses
		for (Config::KeyAction& ka : Config::key_binds)
		{
			if (IsPressed(ka.key))
				ka.action();
		}

		CURSORINFO ci{ sizeof(CURSORINFO) };
		if (GetCursorInfo(&ci)) 
		{
			mouse_hidden = (int)ci.hCursor > 50000 && (int)ci.hCursor < 150000;
			//std::cout << (int)ci.hCursor << std::endl;
			cursor_pos = ci.ptScreenPos;
		}
	}

	int GetHCursorInfo()
	{
		CURSORINFO ci{ sizeof(CURSORINFO) };
		if (GetCursorInfo(&ci))
			return (int)ci.hCursor;

		return -1;
	}

}