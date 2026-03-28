#include "ui/ui.h"

#include "application.h"
#include "window.h"

#include "ui/aim_assist_ui.h"
#include "ui/ui_wrappers.h"
#include "injector.h"

#include <thread>
#include <iostream>

#define IMGUI_DEFINE_MATH_OPERATORS
#include "imgui.h"
#include "imgui_internal.h" // Ex functions

namespace UI
{
	enum class SelectedTab
	{
		AimAssist
	};
	
	void ShowUI()
	{
		const ImGuiViewport* viewport = ImGui::GetMainViewport();
		ImGui::SetNextWindowPos(viewport->Pos);
		ImGui::SetNextWindowSize(viewport->Size);

		constexpr ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar;

		static SelectedTab tab = SelectedTab::AimAssist;

		ImGui::Begin("main", nullptr, window_flags);
		{
			// side bar 
			ImGui::BeginChild("side bar", {ImGui::GetContentRegionAvail().x / 4, 0});
			if (SideButton("Aim Assist", tab == SelectedTab::AimAssist))
				tab = SelectedTab::AimAssist;

			ImGui::SetCursorPosY(ImGui::GetWindowSize().y - 55);

			const char* credit = "made with love by Kunai";
			ImGui::SetCursorPosX(ImGui::GetContentRegionAvail().x / 2 - ImGui::CalcTextSize(credit).x / 2);
			ImGui::TextColored({ 1.0f, 1.0f, 1.0f, 0.3f }, credit);

			ImGui::SetCursorPosX(ImGui::GetContentRegionAvail().x / 2 - ImGui::CalcTextSize(app_version).x / 2);
			ImGui::TextColored({ 1.0f, 1.0f, 1.0f, 0.4f }, app_version);

			ImGui::EndChild();

			ImGui::SameLine();

			ImGui::BeginChild("Setting", {0, 0}, ImGuiChildFlags_Border);

			switch (tab)
			{
			case SelectedTab::AimAssist:
				ShowAimAssistUI();
				break;
			default:
				break;
			}

			ImGui::EndChild();

		}
		ImGui::End();
	}

	static void InjectStatusCallback(const std::string& status)
	{
		STRIKE_LOG("Injector status: {}", status);
		std::cout << status << std::endl;
	}

	void DLLInjectMenu()
	{
		static bool is_ipc_obj_created = false;
		static bool is_injecting = false;

		if (!is_dll_injected)
		{
			HWND minecraft_window = FindWindowA("LWJGL", NULL);
			bool can_inject = minecraft_window && !dll_path.empty() && !is_injecting;

			if (!can_inject)
				ImGui::BeginDisabled();

			if (ImGui::Button("Inject dll"))
			{
				DWORD proc_id;
				GetWindowThreadProcessId(minecraft_window, &proc_id);
				std::cout << "[UI] Inject clicked. Target PID: " << proc_id << ", DLL: " << dll_path.string() << std::endl;

				do
				{
					if (!is_ipc_obj_created)
					{
						if (!ipc.CreateMappedFile("DLLMappingObj"))
						{
							STRIKE_ERROR("Failed to create mapping object");
							break;
						}
						if (!ipc.MapData())
						{
							STRIKE_ERROR("Failed to map IPC data");
							break;
						}
					}

					is_ipc_obj_created = true;
					UpdateIPC();

					is_injecting = true;
					std::thread([proc_id]()
					{
						if (!StandardInject(proc_id, dll_path, InjectStatusCallback))
						{
							STRIKE_ERROR("Failed to inject {} into {}", dll_path.string(), proc_id);
							std::cout << "[UI] INJECTION FAILED" << std::endl;
						}
						else
						{
							is_dll_injected = true;
							std::cout << "[UI] INJECTION SUCCEEDED" << std::endl;
						}

						is_injecting = false;
					}).detach();

				} while (false);

			}

			if (is_injecting)
				ImGui::Text("Injecting...");
			else
				ImGui::Text("Inject Status: %s", inject_status.c_str());

			if (!can_inject)
				ImGui::EndDisabled();

			if (!minecraft_window)
				ImGui::Text("No minecraft window found");
			if (dll_path.empty())
				ImGui::Text("DLL file not found");

			ImGui::Separator();
		}
	}

}