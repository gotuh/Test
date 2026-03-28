#pragma once

namespace Hooks
{
	void HookRawInputData();
	void UnHookRawInputData();
	
	inline long mouse_x = -1;
	inline long mouse_y = -1;
}
