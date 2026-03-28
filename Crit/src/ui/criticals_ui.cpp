#include "criticals_ui.h"

#include "ui/ui_wrappers.h"
#include "ui/ui.h"
#include "modules/criticals_settings.h"

#include "application.h"

#include "configuration.h"
#include "injector.h"

namespace UI
{

	void ShowCriticalsUI()
	{
		BeginGroup("Criticals");
		
		DLLInjectMenu();

		ImGui::BeginDisabled(!is_dll_injected);

		CheckboxSwitch("Enabled", &Criticals::enabled);

		ImGui::SameLine();

		static Config::KeyAction* criticals_toggle_key = Config::GetKey("Criticals Key");

		ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 4);
		KeybindButton(criticals_toggle_key->key);

		ImGui::Checkbox("RMB disable", &Criticals::rmb_disable);
		ImGui::Checkbox("Activate on damage", &Criticals::disable_on_first_hit);
		ImGui::Checkbox("LMB Crit", &Criticals::block_lmb);
		if (!Criticals::block_hit && !Criticals::block_lmb)
		{
			ImVec2 cursor_pos = ImGui::GetCursorPos();
			ImGui::SameLine();
			ImGui::SetCursorPos(ImGui::GetCursorPos() + ImVec2{5.f, 10.f});
			ImGui::TextColored({1, 1, 1, 0.5f}, "One of these should be enabled");
			ImGui::SetCursorPos(cursor_pos);
		}

		ImGui::Checkbox("RMB Crit", &Criticals::block_hit);

		ImGui::DragInt("Combo hit treshold", &Criticals::combo_detect_hit_threshold);

		if (SliderDouble("Start blockhit", &Criticals::motion_down, 0, 200, "%.1f%%"))
		{
			if (Criticals::motion_down > 100 && Criticals::motion_down - 100 > abs(Criticals::motion_release))
				Criticals::motion_down = 100 + abs(Criticals::motion_release) - 1;
		}

		SliderDouble("Stop blockhit", &Criticals::motion_release, -100, 0, "%.1f%%");

		ImGui::Spacing();

		if (is_dll_injected)
			if (ImGui::Button("Retry injection"))
				is_dll_injected = false;

		ImGui::EndDisabled();

		ImGui::EndChild();
	}

}
