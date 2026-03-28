#include "pot_counter_ui.h"
#include "ui/ui.h"
#include "ui/ui_wrappers.h"
#include "application.h"

#include "modules/pot_counter_settings.h"

namespace UI
{
	void ShowPotCounterUI()
	{
		BeginGroup("Pot Counter");

		DLLInjectMenu();

		ImGui::BeginDisabled(!is_dll_injected);

		CheckboxSwitch("Enabled", &PotCounter::enabled);
		ImGui::DragFloat("Font Scale", &PotCounter::font_scale, 0.1f);

		float edited_text_pos[2] = { PotCounter::text_position.x, PotCounter::text_position.y };
		if (ImGui::DragFloat2("Text Position", edited_text_pos))
		{
			PotCounter::text_position.x = edited_text_pos[0];
			PotCounter::text_position.y = edited_text_pos[1];
		}
		ImVec4 color = ImGui::ColorConvertU32ToFloat4(PotCounter::text_color);
		float edited_text_col[3] = {color.x, color.y, color.z};
		if (ImGui::ColorEdit3("Text Color", edited_text_col))
			PotCounter::text_color = ImGui::ColorConvertFloat4ToU32({ edited_text_col[0], edited_text_col[1], edited_text_col[2], 1.f });

		ImGui::Text("Reset counter button");
		ImGui::SameLine();
		KeybindButton(PotCounter::reset_counter_key);

		ImGui::EndDisabled();

		ImGui::EndChild();
	}

}
