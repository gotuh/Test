#include "aim_assist_ui.h"
#include "ui/ui_wrappers.h"
#include "ui/ui.h"
#include "modules/aim_assist_settings.h"

#include "application.h"
#include "configuration.h"

#include <cmath>
#include <vector>

namespace UI
{
	// Helper: float slider with double-click manual input
	static void SpeedSlider(const char* label, float* v, float v_min, float v_max)
	{
		ImGui::PushID(label);
		ImGui::Text("%s", label);
		ImGui::SameLine();
		ImGui::SetCursorPosX(ImMax(ImGui::GetCursorPosX(), ImGui::CalcItemWidth() / 3.f));

		float w = ImGui::CalcItemWidth() - 25.f;
		ImGui::SetNextItemWidth(w);
		ImGui::InputFloat("##input", v, 0, 0, "%.1f");
		*v = ImClamp(*v, v_min, v_max);
		ImGui::PopID();
	}

	// Hash-based pseudo-random for the aim path simulation preview
	static float SimRand(int step, int channel, float time_offset)
	{
		float seed = (float)step * 127.1f + (float)channel * 311.7f + time_offset;
		float val = sinf(seed) * 43758.5453f;
		return val - floorf(val);
	}

	static float SimRandRange(int step, int channel, float time_offset, float mn, float mx)
	{
		return mn + SimRand(step, channel, time_offset) * (mx - mn);
	}

	static ImU32 SpeedColor(float speed_normalized)
	{
		// Green (slow) -> Yellow (mid) -> Red (fast)
		if (speed_normalized < 0.5f)
		{
			float t = speed_normalized * 2.f;
			return IM_COL32((int)(t * 255), 255, 0, 255);
		}
		float t = (speed_normalized - 0.5f) * 2.f;
		return IM_COL32(255, (int)((1.f - t) * 255), 0, 255);
	}

	static void DrawAimPathPreview()
	{
		ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
		float avail_w = ImGui::GetContentRegionAvail().x - 30.f;
		ImVec2 canvas_size = { avail_w > 80.f ? avail_w : 80.f, 90.f };
		ImDrawList* draw = ImGui::GetWindowDrawList();
		ImVec2 canvas_end = { canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y };

		// Background
		draw->AddRectFilled(canvas_pos, canvas_end, IM_COL32(15, 15, 15, 255), 4.0f);
		draw->AddRect(canvas_pos, canvas_end, IM_COL32(40, 40, 40, 255), 4.0f);

		// Center line (ideal straight path)
		float center_y = canvas_pos.y + canvas_size.y * 0.5f;
		draw->AddLine({ canvas_pos.x + 4.f, center_y }, { canvas_end.x - 4.f, center_y },
			IM_COL32(40, 40, 40, 128), 1.0f);

		// Target dot
		draw->AddCircleFilled({ canvas_end.x - 8.f, center_y }, 3.f, IM_COL32(255, 255, 255, 180));

		// Simulation of aim path using current settings
		const int num_steps = 300;
		const float sim_dt = 0.005f;
		float time_seed = 42.0f; // fixed seed: preview only changes when settings change

		struct SimPt { float px, py, speed_norm; };
		std::vector<SimPt> pts;
		pts.reserve(num_steps);

		float sim_yaw = 60.f;
		float dev_cx = 0.f, dev_cy = 0.f;
		float dev_tx = 0.f, dev_ty = 0.f;
		float dev_timer_acc = 999.f;
		float jitter_timer_acc = 999.f;
		float jitter_offset = 0.f;
		float max_speed = 0.001f;

		for (int i = 0; i < num_steps && sim_yaw > 0.2f; i++)
		{
			float abs_yaw = fabsf(sim_yaw);

			// Base strength interpolation by angular distance
			float t = fminf(abs_yaw / 80.f, 1.f);
			float base_str = AimAssist::speed_min + (AimAssist::speed_max - AimAssist::speed_min) * t;

			// Smoothness deceleration zone
			float decel_zone = AimAssist::smoothness * 40.f;
			float strength;
			if (decel_zone < 0.01f)
				strength = base_str;
			else
			{
				float decel_t = fminf(abs_yaw / decel_zone, 1.f);
				strength = decel_t * base_str;
			}

			// Speed jitter
			jitter_timer_acc += sim_dt * 1000.f;
			if (jitter_timer_acc >= 150.f)
			{
				jitter_offset = SimRandRange(i, 0, time_seed,
					-AimAssist::speed_random_delta, AimAssist::speed_random_delta);
				jitter_timer_acc = 0.f;
			}
			float rand_scale = fminf(abs_yaw / 10.f, 1.f);
			strength = fmaxf(0.f, strength + jitter_offset * rand_scale);

			if (strength > max_speed) max_speed = strength;

			// Deviation wobble
			float dev_change_ms = fmaxf(30.f, 200.f - AimAssist::artificial_elevation * 35.f);
			dev_timer_acc += sim_dt * 1000.f;
			if (dev_timer_acc >= dev_change_ms)
			{
				dev_tx = SimRandRange(i, 1, time_seed,
					-AimAssist::deviation_yaw, AimAssist::deviation_yaw);
				dev_ty = SimRandRange(i, 2, time_seed,
					-AimAssist::deviation_pitch, AimAssist::deviation_pitch);
				dev_timer_acc = 0.f;
			}
			float dev_lerp = 0.08f + AimAssist::artificial_elevation * 0.04f;
			dev_cx += (dev_tx - dev_cx) * dev_lerp;
			dev_cy += (dev_ty - dev_cy) * dev_lerp;

			float dev_prox = fminf(abs_yaw / 8.f, 1.f);
			float dy = dev_cy * dev_prox;

			// Map to canvas position
			float progress = 1.f - (sim_yaw / 60.f);
			float px = progress * (canvas_size.x - 16.f);
			pts.push_back({ px, dy, strength });

			// Advance yaw toward target
			sim_yaw -= strength * 0.15f;
		}

		// Draw path segments with speed-based coloring
		float y_scale = canvas_size.y * 0.25f;
		for (size_t i = 1; i < pts.size(); i++)
		{
			float sn = pts[i].speed_norm / max_speed;
			ImU32 col = SpeedColor(sn);

			ImVec2 p1 = { canvas_pos.x + 8.f + pts[i - 1].px,
				center_y + pts[i - 1].py * y_scale };
			ImVec2 p2 = { canvas_pos.x + 8.f + pts[i].px,
				center_y + pts[i].py * y_scale };

			// Clamp within canvas bounds
			p1.y = ImClamp(p1.y, canvas_pos.y + 2.f, canvas_end.y - 2.f);
			p2.y = ImClamp(p2.y, canvas_pos.y + 2.f, canvas_end.y - 2.f);

			draw->AddLine(p1, p2, col, 2.0f);
		}

		ImGui::Dummy(canvas_size);
	}

	void ShowAimAssistUI()
	{
		BeginGroup("Aim Assist");

		DLLInjectMenu();

		ImGui::BeginDisabled(!is_dll_injected);

		// --- General ---
		CheckboxSwitch("Enabled", &AimAssist::enabled);
		ImGui::SameLine();
		ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 4);
		Config::KeyAction* aim_key = Config::GetKey("AimAssist Key");
		KeybindButton(aim_key->key);

		ImGui::Spacing();

		// --- Conditions ---
		ImGui::TextColored({0.6f, 0.6f, 0.6f, 1.f}, "Conditions");
		ImGui::Spacing();
		CheckboxSwitch("On Click", &AimAssist::on_click);
		CheckboxSwitch("Weapons only", &AimAssist::weapons_only);
		CheckboxSwitch("Sprint only", &AimAssist::sprint_only);
		CheckboxSwitch("Break blocks", &AimAssist::break_blocks);
		CheckboxSwitch("Ignore invisibles", &AimAssist::ignore_invisible);
		CheckboxSwitch("Ignore behind blocks", &AimAssist::ignore_behind_blocks);

		ImGui::Spacing();
		ImGui::Separator();
		ImGui::Spacing();

		// --- Targeting ---
		ImGui::TextColored({0.6f, 0.6f, 0.6f, 1.f}, "Targeting");
		ImGui::Spacing();
		SliderInt("FOV", &AimAssist::fov, 1, 360);
		SliderInt("Min FOV", &AimAssist::min_fov, 0, 180);
		if (AimAssist::min_fov > AimAssist::fov)
			AimAssist::min_fov = AimAssist::fov;

		SliderInt("Min blocks", &AimAssist::min_blocks, 1, 6);
		SliderInt("Max blocks", &AimAssist::max_blocks, 1, 6);
		if (AimAssist::min_blocks > AimAssist::max_blocks)
			AimAssist::max_blocks = AimAssist::min_blocks;

		SliderInt("Min multipoint", &AimAssist::min_multipoint, 0, 100, "%d%%");
		SliderInt("Max multipoint", &AimAssist::max_multipoint, 0, 100, "%d%%");
		if (AimAssist::min_multipoint > AimAssist::max_multipoint)
			AimAssist::max_multipoint = AimAssist::min_multipoint;

		ImGui::Spacing();
		ImGui::Separator();
		ImGui::Spacing();

		// --- Speed & Smoothing ---
		ImGui::TextColored({0.6f, 0.6f, 0.6f, 1.f}, "Speed & Smoothing");
		ImGui::Spacing();
		SpeedSlider("Speed min", &AimAssist::speed_min, 1.f, 1000.f);
		SpeedSlider("Speed max", &AimAssist::speed_max, 1.f, 1000.f);
		if (AimAssist::speed_min > AimAssist::speed_max)
			AimAssist::speed_max = AimAssist::speed_min;

		SliderFloat("Smoothness", &AimAssist::smoothness, 0.f, 5.f, "%.2f");
		SliderFloat("Speed jitter", &AimAssist::speed_random_delta, 0.f, 10.f);

		ImGui::Spacing();
		ImGui::Separator();
		ImGui::Spacing();

		// --- Timing ---
		ImGui::TextColored({0.6f, 0.6f, 0.6f, 1.f}, "Timing");
		ImGui::Spacing();
		SliderInt("Reaction delay (ms)", &AimAssist::first_reaction_delay_ms, 0, 500);

		float lock_dur = (float)AimAssist::lock_duration_ms;
		if (SliderFloat("Lock duration (ms)", &lock_dur, 0.f, 2000.f, "%.0f"))
			AimAssist::lock_duration_ms = (double)lock_dur;

		float cd = (float)AimAssist::cooldown_ms;
		if (SliderFloat("Cooldown (ms)", &cd, 0.f, 2000.f, "%.0f"))
			AimAssist::cooldown_ms = (double)cd;

		ImGui::Spacing();
		ImGui::Separator();
		ImGui::Spacing();

		// --- Deviation ---
		ImGui::TextColored({0.6f, 0.6f, 0.6f, 1.f}, "Deviation");
		ImGui::Spacing();
		SliderFloat("Deviation Yaw", &AimAssist::deviation_yaw, 0.f, 10.f, "%.2f");
		SliderFloat("Deviation Pitch", &AimAssist::deviation_pitch, 0.f, 10.f, "%.2f");
		SliderFloat("Artificial Elevation", &AimAssist::artificial_elevation, 0.f, 5.f, "%.1f");

		ImGui::Spacing();
		ImGui::Spacing();

		// --- Aim Path Preview ---
		ImGui::TextColored({0.6f, 0.6f, 0.6f, 1.f}, "Aim Path Preview");
		ImGui::Spacing();
		DrawAimPathPreview();

		ImGui::EndDisabled();

		ImGui::EndChild();
	}
}
