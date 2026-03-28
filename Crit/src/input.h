#pragma once

namespace Input
{
	bool IsDown(int key);
	bool IsPressed(int key);

	bool IsCursorHidden();

	void SendMouseLeftDown();
	void SendMouseLeftUp();

	// updates mouse status and checks for keybind presses
	void Update();

	int GetHCursorInfo();
}
