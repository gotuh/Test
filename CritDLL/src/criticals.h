#pragma once

#include "jni.h"
#include "../Crit/src/modules/criticals_settings.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace Criticals
{

	inline bool block_leftmouse = false;

	inline void BlockClicks()
	{
		if (Criticals::block_lmb)
		{
			block_leftmouse = true;
		}
		if (Criticals::block_hit)
		{
			POINT pt;
			GetCursorPos(&pt);
			PostMessageA(GetForegroundWindow(), WM_RBUTTONDOWN, MKF_RIGHTBUTTONDOWN, LPARAM((pt.x, pt.y)));
		}
	}

	inline void UnblockClicks()
	{
		if (Criticals::block_lmb)
		{
			block_leftmouse = false;
		}
		if (Criticals::block_hit)
		{
			POINT pt;
			GetCursorPos(&pt);
			PostMessageA(GetForegroundWindow(), WM_RBUTTONUP, 0, LPARAM((pt.x, pt.y)));
		}
	}

	void Update(JNIEnv* env);
}
