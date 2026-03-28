#include "window.h"

#include "application.h"
#include "ui/ui.h"
#include "ui/resources/font_normal.h"
#include "ui/resources/font_bold.h"

//#define STB_IMAGE_IMPLEMENTATION    
//#include "stb/stb_image.h"

#include "imgui/imgui.h"
#include "imgui/backends/imgui_impl_dx9.h"
#include "imgui/backends/imgui_impl_win32.h"
#include "imgui/implot.h"
#include <d3d9.h>
#include <tchar.h>

static LPDIRECT3D9              pD3D = nullptr;
static LPDIRECT3DDEVICE9        pd3dDevice = nullptr;
static bool                     DeviceLost = false;

static UINT                     ResizeWidth = 0, ResizeHeight = 0;
static D3DPRESENT_PARAMETERS    d3dpp = {};

static HWND hwnd;
static WNDCLASSEXW wc;

static ImVec4 clear_color = ImVec4(0.01f, 0.01f, 0.01f, 1.00f);

bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void ResetDevice();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

static ImGuiIO* io = nullptr;

static bool is_window_initialized = false;

bool WindowCreate()
{
	// Create application window
	//ImGui_ImplWin32_EnableDpiAwareness();
	wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"Window", nullptr };
	::RegisterClassExW(&wc);
	hwnd = ::CreateWindowW(wc.lpszClassName, L"Aim Research", WS_OVERLAPPEDWINDOW, 100, 100, 1350, 900, nullptr, nullptr, wc.hInstance, nullptr);

	// Initialize Direct3D
	if (!CreateDeviceD3D(hwnd))
	{
		CleanupDeviceD3D();
		::UnregisterClassW(wc.lpszClassName, wc.hInstance);
		return false;
	}

	// Show the window
	::ShowWindow(hwnd, SW_SHOWDEFAULT);
	::UpdateWindow(hwnd);

	// Setup Dear ImGui context
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImPlot::CreateContext();
	io = &ImGui::GetIO();

	// Setup Dear ImGui style
	ImGui::StyleColorsDark();
	//ImGui::StyleColorsLight();

	// Logo resource
	//logo_texture = CreateTextureFromMemory(logo_data, sizeof(logo_data));

	// Setup Platform/Renderer backends
	ImGui_ImplWin32_Init(hwnd);
	ImGui_ImplDX9_Init(pd3dDevice);

	ImFontConfig font_config;
	font_config.PixelSnapH = false;
	font_config.OversampleH = 5;
	font_config.OversampleV = 5;
	font_config.RasterizerMultiply = 1.2f;

	// Load Fonts
	// - If no fonts are loaded, dear imgui will use the default font. You can also load multiple fonts and use ImGui::PushFont()/PopFont() to select them.
	// - AddFontFromFileTTF() will return the ImFont* so you can store it if you need to select the font among multiple.
	// - If the file cannot be loaded, the function will return a nullptr. Please handle those errors in your application (e.g. use an assertion, or display an error and quit).
	// - The fonts will be rasterized at a given size (w/ oversampling) and stored into a texture when calling ImFontAtlas::Build()/GetTexDataAsXXXX(), which ImGui_ImplXXXX_NewFrame below will call.
	// - Use '#define IMGUI_ENABLE_FREETYPE' in your imconfig file to use Freetype for higher quality font rendering.
	// - Read 'docs/FONTS.md' for more instructions and details.
	// - Remember that in C/C++ if you want to include a backslash \ in a string literal you need to write a double backslash \\ !
	//io->Fonts->AddFontDefault();
	//io->Fonts->AddFontFromFileTTF("c:\\Windows\\Fonts\\segoeui.ttf", 18.0f);
	//io->Fonts->AddFontFromFileTTF("../../misc/fonts/DroidSans.ttf", 16.0f);
	//io->Fonts->AddFontFromFileTTF("../../misc/fonts/Roboto-Medium.ttf", 16.0f);
	//io->Fonts->AddFontFromFileTTF("../../misc/fonts/Cousine-Regular.ttf", 15.0f);
	//ImFont* font = io->Fonts->AddFontFromFileTTF("c:\\Windows\\Fonts\\ArialUni.ttf", 18.0f, nullptr, io->Fonts->GetGlyphRangesJapanese());
	//IM_ASSERT(font != nullptr);

	Font::normal = io->Fonts->AddFontFromMemoryCompressedTTF(font_normal_base85_compressed_data, font_normal_base85_compressed_size, 14.5f, &font_config);
	Font::bold = io->Fonts->AddFontFromMemoryCompressedTTF(font_bold_base85_compressed_data, font_bold_base85_compressed_size, 14.5f, &font_config);

	UI::Settings::main_col_u32 = ImGui::ColorConvertFloat4ToU32(UI::Settings::main_col);

	return true;
}

void WindowRender()
{
	// Poll and handle messages (inputs, window resize, etc.)
	// See the WndProc() function below for our to dispatch events to the Win32 backend.
	MSG msg;
	while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE))
	{
		::TranslateMessage(&msg);
		::DispatchMessage(&msg);
		if (msg.message == WM_QUIT)
			g_is_running = false;
	}

	// Handle lost D3D9 device
	if (DeviceLost)
	{
		STRIKE_TRACE("Device lost");
		HRESULT hr = pd3dDevice->TestCooperativeLevel();
		if (hr == D3DERR_DEVICELOST)
		{
			::Sleep(10);
			return;
		}
		if (hr == D3DERR_DEVICENOTRESET)
			ResetDevice();
		DeviceLost = false;
	}

	// Handle window resize (we don't resize directly in the WM_SIZE handler)
	if (ResizeWidth != 0 && ResizeHeight != 0)
	{
		d3dpp.BackBufferWidth = ResizeWidth;
		d3dpp.BackBufferHeight = ResizeHeight;
		ResizeWidth = ResizeHeight = 0;
		ResetDevice();
	}

	// Start the Dear ImGui frame
	ImGui_ImplDX9_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();

	// ui 
	UI::ShowUI();

	pd3dDevice->SetRenderState(D3DRS_ZENABLE, FALSE);
	pd3dDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
	pd3dDevice->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);

	D3DCOLOR clear_col_dx = D3DCOLOR_RGBA((int)(clear_color.x * clear_color.w * 255.0f), (int)(clear_color.y * clear_color.w * 255.0f), (int)(clear_color.z * clear_color.w * 255.0f), (int)(clear_color.w * 255.0f));
	pd3dDevice->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, clear_col_dx, 1.0f, 0);
	if (pd3dDevice->BeginScene() >= 0)
	{
		ImGui::Render();
		ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
		pd3dDevice->EndScene();
	}
	HRESULT result = pd3dDevice->Present(nullptr, nullptr, nullptr, nullptr);
	if (result == D3DERR_DEVICELOST)
		DeviceLost = true;
}

void WindowDestroy()
{
	STRIKE_LOG("Closing window");

	// Cleanup
	ImGui_ImplDX9_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();

	CleanupDeviceD3D();
	::DestroyWindow(hwnd);
	::UnregisterClassW(wc.lpszClassName, wc.hInstance);
}

void WindowHide()
{
	is_window_hidden = true;
	ShowWindow(hwnd, SW_HIDE);
}

void WindowShow()
{
	is_window_hidden = false;
	ShowWindow(hwnd, SW_SHOW);
}

bool WindowIsFocused(std::string_view name)
{
	return GetForegroundWindow() == FindWindowA(nullptr, name.data());
}

bool WindowIsFocusedByClass(std::string_view name)
{
	return GetForegroundWindow() == FindWindowA(name.data(), nullptr);
}

HWND GetWindowHandle()
{
	return hwnd;
}
//
//LPDIRECT3DTEXTURE9 CreateTextureFromMemory(unsigned char* image_data, int image_data_size)
//{
//	int width, height, channels;
//	unsigned char* decoded_data = stbi_load_from_memory(image_data, image_data_size, &width, &height, &channels, 4); // Force RGBA
//
//	if (decoded_data == nullptr)
//	{
//		// Error decoding image
//		return nullptr;
//	}
//
//	for (int i = 0; i < width * height * 4; i += 4) {
//		// Swap the Red and Blue channels to match BGRA format
//		std::swap(decoded_data[i], decoded_data[i + 2]); 
//	}
//
//	// Create the DirectX texture
//	LPDIRECT3DTEXTURE9 texture;
//	HRESULT res = pd3dDevice->CreateTexture(width, height, 1, D3DUSAGE_DYNAMIC, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &texture, NULL);
//
//	if (res != D3D_OK)
//	{
//		STRIKE_ERROR("Call to CreateTexture Failed: {}", res);
//		return nullptr;
//	}
//
//	D3DLOCKED_RECT rect;
//	if (SUCCEEDED(texture->LockRect(0, &rect, NULL, D3DLOCK_DISCARD))) 
//	{
//		memcpy(rect.pBits, decoded_data, width * height * 4);
//		texture->UnlockRect(0);
//	}
//
//	for (int y = 0; y < height; y++) 
//		memcpy((unsigned char*)rect.pBits + y * rect.Pitch, decoded_data + y * width * 4, width * 4);
//
//	stbi_image_free(decoded_data);
//
//	return texture;
//}

bool CreateDeviceD3D(HWND hWnd)
{
	if ((pD3D = Direct3DCreate9(D3D_SDK_VERSION)) == nullptr)
		return false;

	// Create the D3DDevice
	ZeroMemory(&d3dpp, sizeof(d3dpp));
	d3dpp.Windowed = TRUE;
	d3dpp.MultiSampleType = D3DMULTISAMPLE_4_SAMPLES;
	d3dpp.MultiSampleQuality = 0;
	d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
	d3dpp.BackBufferFormat = D3DFMT_UNKNOWN; // Need to use an explicit format with alpha if needing per-pixel alpha composition.
	d3dpp.EnableAutoDepthStencil = TRUE;
	d3dpp.AutoDepthStencilFormat = D3DFMT_D16;
	d3dpp.PresentationInterval = D3DPRESENT_INTERVAL_ONE;           // Present with vsync
	if (pD3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hWnd, D3DCREATE_HARDWARE_VERTEXPROCESSING, &d3dpp, &pd3dDevice) < 0)
		return false;

	return true;
}

void CleanupDeviceD3D()
{
	if (pd3dDevice) 
	{
		pd3dDevice->Release(); 
		pd3dDevice = nullptr;
	}
	if (pD3D) 
	{
		pD3D->Release();
		pD3D = nullptr;
	}
}

void ResetDevice()
{
	ImGui_ImplDX9_InvalidateDeviceObjects();
	if (logo_texture)
		logo_texture->Release();

	HRESULT hr = pd3dDevice->Reset(&d3dpp);
	if (hr == D3DERR_INVALIDCALL)
		IM_ASSERT(0);

	ImGui_ImplDX9_CreateDeviceObjects();
	//logo_texture = CreateTextureFromMemory(logo_data, sizeof(logo_data));
}

// Forward declare message handler from imgui_impl_win32.cpp
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Win32 message handler
// You can read the io->WantCaptureMouse, io->WantCaptureKeyboard flags to tell if dear imgui wants to use your inputs.
// - When io->WantCaptureMouse is true, do not dispatch mouse input data to your main application, or clear/overwrite your copy of the mouse data.
// - When io->WantCaptureKeyboard is true, do not dispatch keyboard input data to your main application, or clear/overwrite your copy of the keyboard data.
// Generally you may always pass all inputs to dear imgui, and hide them from your application based on those two flags.
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
		return true;

	switch (msg)
	{
	case WM_SIZE:
		if (wParam == SIZE_MINIMIZED)
			return 0;
		ResizeWidth = (UINT)LOWORD(lParam); // Queue resize
		ResizeHeight = (UINT)HIWORD(lParam);
		return 0;
	case WM_SYSCOMMAND:
		if ((wParam & 0xfff0) == SC_KEYMENU) // Disable ALT application menu
			return 0;
		break;
	case WM_DESTROY:
		::PostQuitMessage(0);
		return 0;
	}
	return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}

