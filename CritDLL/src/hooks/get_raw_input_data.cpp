#include "pch.h"
#include "get_raw_input_data.h"

#include "hooks.h"

#include "main.h"
#include "aim_assist.h"

namespace Hooks
{
	typedef UINT(WINAPI* TGetRawInputData)(
		HRAWINPUT hRawInput,
		UINT      uiCommand,
		LPVOID    pData,
		PUINT     pcbSize,
		UINT      cbSizeHeader);

	static inline TGetRawInputData oGetRawInputData = nullptr;

	static UINT GetRawInputDataDetour(
		HRAWINPUT hRawInput,
		UINT      uiCommand,
		LPVOID    pData,
		PUINT     pcbSize,
		UINT      cbSizeHeader);

	static void* optr = nullptr;
	static bool hook_enabled = false;

	static UINT GetRawInputDataDetour(HRAWINPUT hRawInput, UINT uiCommand, LPVOID pData, PUINT pcbSize, UINT cbSizeHeader)
	{
		UINT result = oGetRawInputData(hRawInput, uiCommand, pData, pcbSize, cbSizeHeader);
		if (result == -1 || uiCommand != RID_INPUT)
			return result;

		RAWINPUT* raw = reinterpret_cast<RAWINPUT*>(pData);

		if (raw && raw->header.dwType == RIM_TYPEMOUSE)
		{
			// Inject aim assist delta into the raw input before Minecraft reads it
			long dx = AimAssist::pending_dx.exchange(0, std::memory_order_relaxed);
			long dy = AimAssist::pending_dy.exchange(0, std::memory_order_relaxed);
			raw->data.mouse.lLastX += dx;
			raw->data.mouse.lLastY += dy;

			mouse_x = raw->data.mouse.lLastX;
			mouse_y = raw->data.mouse.lLastY;
		}

		return result;
	}

	void HookRawInputData()
	{
		if (!optr)
			optr = CreateHook("User32.dll", "GetRawInputData", &GetRawInputDataDetour, reinterpret_cast<LPVOID*>(&oGetRawInputData));

		if (!hook_enabled)
		{
			MH_STATUS status = MH_EnableHook(optr);
			if (status != MH_OK)
				STRIKE_ERROR("RawInputData Hook enable failed: {}", (int)status);
			hook_enabled = true;
		}
	}

	void UnHookRawInputData()
	{
		if (hook_enabled)
		{
			MH_DisableHook(optr);
			hook_enabled = false;
		}
	}

}
