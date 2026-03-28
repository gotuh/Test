#include "pch.h"
#include "hooks.h"

#include "main.h"

namespace Hooks
{
	void* CreateHook(const char* modName, const char* procName, void* detour, void** original)
	{
		static bool is_mh_initialized = false;

		void* res = nullptr;
		if (!is_mh_initialized)
		{
			if (MH_Initialize() != MH_OK)
			{
				STRIKE_ERROR("[Hook] failed to initialize minhook");
				return nullptr;
			}
		}

		STRIKE_LOG("[Hook] Creating hook {} {}", modName, procName);

		is_mh_initialized = true;

		HMODULE mod = GetModuleHandleA(modName);
		if (!mod)
		{
			STRIKE_ERROR("[Hook] Failled to get module handle {}", modName);
			return nullptr;
		}

		res = static_cast<void*>(GetProcAddress(mod, procName));
		STRIKE_LOG("[Hook] Creating hook modname: {} procname {} optr: {}", modName, procName, res);

		if (!res)
		{
			STRIKE_LOG("[Hook] GetProcAddress return nullptr for procname {}", procName);
			return nullptr;
		}

		MH_STATUS status = MH_CreateHook(res, detour, original);

		if (status != MH_OK)
		{
			STRIKE_ERROR("[Hook] Failed to create hook: {}", (int)status);
			return nullptr;
		}

		return res;
	}

}