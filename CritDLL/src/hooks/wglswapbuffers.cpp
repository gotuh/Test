#include "pch.h"
#include "hooks.h"
#include "wglswapbuffers.h"

#include "main.h"
#include "imgui/backends/imgui_impl_opengl2.h"
#include "imgui/backends/imgui_impl_win32.h"
#include "resources/font_normal.h"

#include "imgui_render.h"

#include "implot.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace Hooks
{
	typedef bool(WINAPI* twglSwapBuffers) (HDC hDc);
	typedef LONG_PTR(CALLBACK* tWndProc) (HWND, UINT, WPARAM, LPARAM);

	static twglSwapBuffers owglSwapBuffers;
	static tWndProc oWndProc = nullptr;

	static std::array<int, 4> viewport;
	static int screen_width = 0;
	static int screen_height = 0;

	static LONG_PTR WINAPI WndProcHook(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
	{
		if (msg == WM_KEYDOWN)
		{
			bool capture_debug_input_prev = capture_debug_input;
			if (wParam == VK_ESCAPE && capture_debug_input)
				capture_debug_input = false;
			if (wParam == VK_INSERT)
				capture_debug_input = !capture_debug_input;

			if (capture_debug_input != capture_debug_input_prev)
			{
				static POINT cursor_pos{ -1, -1 };
				if (capture_debug_input)
				{
					// opened the menu 

					// save cursor pos
					GetCursorPos(&cursor_pos);
				}
				else
				{
					// closed the menu

					// set cursor pos to original position to prevent the flicking
					if (cursor_pos.x != -1 || cursor_pos.y != -1)
						SetCursorPos(cursor_pos.x, cursor_pos.y);
				}
			}
		}

		if (capture_debug_input && GetForegroundWindow() == hwnd)
		{
			ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam);
			return true;
		}

		return CallWindowProc(oWndProc, hwnd, msg, wParam, lParam);
	}

	static bool WINAPI Hook(HDC dc)
	{
		hwnd = WindowFromDC(dc);

		if (!oWndProc)
		{
			oWndProc = reinterpret_cast<tWndProc>(SetWindowLongPtr(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(WndProcHook)));
		}

		HGLRC oCtx = wglGetCurrentContext();

		static HGLRC ctx = nullptr;
		static int init_stage = 0;

		glGetIntegerv(GL_VIEWPORT, viewport.data());

		// check for viewport dimensions change
		if (screen_width != viewport[2] || screen_height != viewport[3])
		{
			RECT r;
			GetWindowRect(GetDesktopWindow(), &r);

			RECT mc_rect;
			GetWindowRect(hwnd, &mc_rect);
			window_rect.store(mc_rect);

			if (init_stage != 0)
			{
				if ((viewport[2] == r.right && viewport[3] == r.bottom)
					||
					(screen_width == r.right && screen_height == r.bottom))
				{
					STRIKE_LOG("[HSwapBuffers] Switching fullscreen");

					ImGui_ImplWin32_Init(hwnd);
					ImGui_ImplOpenGL2_Init();
				}
			}
		}

		screen_width = viewport[2];
		screen_height = viewport[3];

		if (init_stage == 0)
		{
			ctx = wglCreateContext(dc);
			wglMakeCurrent(dc, ctx);
			glMatrixMode(GL_PROJECTION);
			glLoadIdentity();

			glOrtho(0, viewport[2], viewport[3], 0, 1, -1);
			glMatrixMode(GL_MODELVIEW);
			glLoadIdentity();
			glClearColor(0, 0, 0, 1);

			init_stage = 1;
		}

		wglMakeCurrent(dc, ctx);

		if (init_stage == 1)
		{
			ImGui::CreateContext();
			ImPlot::CreateContext();
			ImGui_ImplWin32_Init(hwnd);
			ImGui_ImplOpenGL2_Init();
			auto io = &ImGui::GetIO(); (void)io;
			io->Fonts->AddFontDefault();
			text_font = io->Fonts->AddFontFromMemoryCompressedTTF(font_normal_base85_compressed_data, font_normal_base85_compressed_size, 30.f);
			init_stage = 3;
		}

		auto& io = ImGui::GetIO();
		io.DisplaySize = { (float)(screen_width), (float)(screen_height) };

		ImGui_ImplOpenGL2_NewFrame();
		ImGui_ImplWin32_NewFrame();
		ImGui::NewFrame();

		const auto draw = ImGui::GetForegroundDrawList();

		if (capture_debug_input)
		{
			const char* msg = "DEBUG INPUT CAPTURED [INS OR ESC TO CLOSE]";
			ImVec2 msg_size = ImGui::CalcTextSize(msg);
			constexpr ImU32 red = IM_COL32(255, 0, 0, 255);

			ImFont* font = ImGui::GetDefaultFont();

			float scale = ImSin(ImGui::GetTime() * 10.f) * 2 + 40.f;
			draw->AddText(font, scale, {io.DisplaySize.x / 2 - msg_size.x - scale * 2, 50.f}, red, msg);
		}

		OnRenderImGui(draw);

		ImGui::EndFrame();
		ImGui::Render();
		ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());

		wglMakeCurrent(dc, oCtx);
		return owglSwapBuffers(dc);
	}

	void SetWGLSwapBuffersHook()
	{
		if (!CreateHook("opengl32.dll", "wglSwapBuffers", Hook, (void**)&owglSwapBuffers))
			STRIKE_ERROR("Failed to hook wglSwapBuffers");
	}

	void WGLSwapBuffersDispose()
	{
		SetWindowLongPtr(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(oWndProc));
	}

}
