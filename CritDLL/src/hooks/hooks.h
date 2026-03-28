#pragma once

#include "MinHook.h"

namespace Hooks
{
	// returns pointer to original function 
	void* CreateHook(const char* modName, const char* procName, void* detour, void** original);
}