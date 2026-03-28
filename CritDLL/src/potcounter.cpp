#include "pch.h"
#include "potcounter.h"

#include "mc/mc.h"
#include "mc/world.h"
#include "mc/player.h"
#include "mc/helpers.h"

#include "vars_updater.h"

#include "main.h"
#include "timer.h"
#include <deque>

#include "imgui_render.h"

namespace PotCounter
{
	static std::string pot_count_str = "0";

	struct ProjectileEx : Projectile
	{
		Vec3d d_position;
		bool d_pos_set;
		bool valid;
	};

	void Update(JNIEnv* env)
	{
		if (!enabled)
			return;

		const PlayerEntityEx& local_player = vars_updater::GetLocalPlayer();

		static std::array<std::string, 9> slots_prev = local_player.inventory;
		static std::set<int> thrown_slots{};
		static int potions_we_threw = 0;

		// after game vars 
		bool after_game = false;

		for (int i = 0; i < 9; i++)
		{
			// mmc after game thing which removes inventory,
			// make sure it doesn't count as potting
			if (!after_game && i == 0 && local_player.inventory[0].find("Play") != std::string::npos)
			{
				after_game = true;
				break;
			}

			//std::cout << pot_id << ' ';
 			if (slots_prev[i].find("Splash") != std::string::npos
				&& local_player.inventory[i].find("Splash") == std::string::npos
				&& !thrown_slots.contains(i))
			{
				if (!MC::IsInInventory(env))
				{
					potions_we_threw++;
					pot_diff--;
					thrown_slots.emplace(i);
					pot_count_str = std::to_string(pot_diff);
				}
			}	

			// check refill 
			if (local_player.inventory[i].find("Splash") != std::string::npos && thrown_slots.contains(i))
			{
				thrown_slots.erase(i);
			}
		}

		if (after_game)
		{
			pot_diff += potions_we_threw;
			pot_count_str = std::to_string(pot_diff);
			potions_we_threw = 0;
		}

		//std::cout << std::endl;
		slots_prev = local_player.inventory;

		static Vec3d prev_position = local_player.position;

		// reset when teleporting or pressing reset key 
		if (GetAsyncKeyState(reset_counter_key) || local_player.position.dist(prev_position) > 200)
		{
			potions_we_threw = 0;
			pot_diff = 0;
			pot_count_str = std::to_string(pot_diff);
		}

		prev_position = local_player.position;

		// look for enemy
		Vec3d enemy_pos{};

		for (const PlayerEntity& player : vars_updater::GetPlayers())
		{
			enemy_pos = player.position;
			float dist = local_player.position.dist(player.position);
		}

		 //object - still valid 
		static std::unordered_map<int, ProjectileEx> spawned_potions;
		for (auto& [_, p] : spawned_potions)
			p.valid = false;

		// #TODO: DOESN"T DETECT WHEN LOOKING DIRECTLY UP OR DOWN 
		// DOESNT DETECT PTIONS ?!? WT

		// used to detect other potions
		bool check_other_potion_use = false;
		int curr_id = -1;

		//check if a potion in the game as a projectile, 
		//if the player didn't throw his potion then the enemy did.
		//const std::vector<jobject>& entities = MC::GetEntities(world, env);
		for (const Projectile& e : vars_updater::GetPotionsInWorld())
		{
			// get id 
			auto it = spawned_potions.find(e.id);
			if (it != spawned_potions.end())
			{
				it->second.valid = true;
			}
			else
			{
				potions_we_threw--;
				spawned_potions[e.id].valid = true;
			}
		}

		if (potions_we_threw < 0)
		{
			pot_diff += abs(potions_we_threw);
			pot_count_str = std::to_string(pot_diff);
			potions_we_threw = 0;
		}

		auto it = spawned_potions.begin();
		while (it != spawned_potions.end())
		{
			if (!(*it).second.valid)
				it = spawned_potions.erase(it);
			else
				it++;
		}
	}

	void DrawCount(ImDrawList* draw)
	{
		if (!PotCounter::enabled)
			return;

		//ImGui::Begin("Bradda", nullptr, ImGuiWindowFlags_NoBackground);

		//ImGui::SetCursorScreenPos({text_position.x, text_position.y});
		//ImGui::Text(pot_count_str.c_str());

		//ImGui::End();

		//ImGui::TextColored(text_color, pot_count_str.c_str());
		//draw->AddCircleFilled({ text_position.x, text_position.y }, 10.f, IM_COL32_BLACK);
		ImGui::GetIO().FontGlobalScale = font_scale;

		ImGuiWindowFlags window_flags = 0;
		window_flags |= ImGuiWindowFlags_NoBackground;
		window_flags |= ImGuiWindowFlags_NoTitleBar;
		window_flags |= ImGuiWindowFlags_NoScrollbar;
		window_flags |= ImGuiWindowFlags_NoResize;
		window_flags |= ImGuiWindowFlags_NoSavedSettings;

		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {1.f, 1.f}); // fix weird clipping of text
		ImGui::SetNextWindowPos({text_position.x, text_position.y});
		ImGui::SetNextWindowSize({ 100, 100 });
		ImGui::Begin("wind", nullptr, window_flags);

		ImVec4 text_col_v4 = ImGui::ColorConvertU32ToFloat4(text_color);
		ImGui::PushFont(text_font);
		ImGui::TextColored(text_col_v4, pot_count_str.c_str());
		ImGui::PopFont();
		
		//draw->AddText(text_font, font_size, { text_position.x, text_position.y}, text_color, pot_count_str.c_str());

		ImGui::End();
		
		ImGui::PopStyleVar(1);

	}

}

