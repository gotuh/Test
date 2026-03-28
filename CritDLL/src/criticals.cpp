#include "pch.h"
#include "criticals.h"

#include "mc/mc.h"
#include "mc/world.h"
#include "mc/player.h"
#include "math_utils.h"
#include "vars_updater.h"

#include "main.h"
#include "timer.h"

namespace Criticals
{
	static bool blockedlmb = false;
	static int combo = 0;
	static bool getting_combod = false;
	static bool giving_combo = false;
	static bool in_fight = true;

	inline static void CheckInFight(int player_hurttime, int target_hurttime)
	{
		static int hurttime_prev = 0;
		static bool in_fight_prev = in_fight;
		static Utils::Timer in_fight_timer;

		if (target_hurttime > 0 || player_hurttime > 0)
			in_fight = true;

		if (in_fight_prev != in_fight)
			in_fight_timer.Start();

		in_fight_prev = in_fight;

		if (!getting_combod && target_hurttime == 0 && player_hurttime > 0)
		{
			combo = 0;
			hurttime_prev = player_hurttime;
			getting_combod = true;
			combo++;
			in_fight_timer.Start();
		}

		if (!giving_combo && target_hurttime > 0 && player_hurttime == 0)
		{
			combo = 0;
			hurttime_prev = target_hurttime;
			giving_combo = true;
			combo++;
			in_fight_timer.Start();
		}

		if (getting_combod)
		{
			if (player_hurttime > hurttime_prev)
			{
				in_fight_timer.Start();
				combo++;
			}

			hurttime_prev = player_hurttime;

			if (target_hurttime > 0)
			{
				combo = 0;
				getting_combod = false;
			}
		}

		else if (giving_combo)
		{
			if (target_hurttime > hurttime_prev)
			{
				in_fight_timer.Start();
				combo++;
			}

			hurttime_prev = target_hurttime;

			if (player_hurttime > 0)
			{
				combo = 0;
				giving_combo = false;
			}
		}

		if (in_fight && player_hurttime == 0 && target_hurttime == 0)
		{
			if (in_fight_timer.Elapsed<std::chrono::milliseconds>() > 600)
				in_fight = false;
		}
	}

	// Resets all vars to default
	inline static void Reset()
	{
		if (blockedlmb)
			UnblockClicks();

		blockedlmb = false;
		combo = 0;
		getting_combod = false;
		giving_combo = false;
		in_fight = true;
	}

	void Update(JNIEnv* env)
	{
		if (!Criticals::enabled)
		{
			Reset();
			return;
		}

		if (Criticals::rmb_disable && GetAsyncKeyState(VK_RBUTTON) & 0x8000)
		{
			Reset();
			return;
		}

		const PlayerEntityEx& local_player = vars_updater::GetLocalPlayer();

		PlayerEntity target;
		bool target_found = false;
		float dist = FLT_MAX;

		int target_hurttime = 0;
		static int target_hurttime_prev = 0;

		// find target
		for (const PlayerEntity& player : vars_updater::GetPlayers())
		{
			dist = local_player.position.dist(player.position);
			//Utils::Rotation angles = Utils::GetAngles( local_player.position, pos);
			//float yaw_diff = Utils::WrapTo180(-(player_yaw - angles.yaw));
			//std::cout << yaw_diff << std::endl;

			if (dist < 10.f)
			{
				//std::cout << "FOUND" << std::endl;
				target = player;
				target_hurttime = target.hurttime;
				target_found = true;
				break;
			}

			//env->DeleteLocalRef(player);
		}

		if (!target_found)
		{
			Reset();
			return;
		}

		static double hit_start_y = local_player.position.y;
		static double hit_max_y = local_player.position.y;

		float partial_tick = MC::GetPartialTick(env);
		float render_partial_tick = MC::GetRenderPartialTick(env);

		float smooth_y = std::lerp(local_player.position_last_tick.y, local_player.position.y, render_partial_tick);

		// update y pos delta and accel
		static float smooth_y_prev = smooth_y;
		static float smooth_y_delta = smooth_y - smooth_y_prev;
		float smooth_yd = smooth_y - smooth_y_prev;
		static float smooth_yd_smooth = 0;
		smooth_yd_smooth = std::lerp(smooth_yd_smooth, smooth_yd, partial_tick);
		if (smooth_y_prev != smooth_y)
			smooth_y_delta = smooth_y - smooth_y_prev;
		smooth_y_prev = smooth_y;

		if (local_player.hurttime == 0)
		{
			hit_start_y = local_player.position.y;
			hit_max_y = hit_start_y + 0.954077;
		}

		if (Criticals::disable_on_first_hit)
		{
			static Utils::Timer idle_timer;
			static bool idle_timer_started = false;
			static bool skip = true;

			if (!skip)
			{
				//std::cout << target_hurttime_prev << ' ' << target_hurttime << std::endl;
				// check if we want to skip 
				if (target_hurttime_prev != target_hurttime && target_hurttime == 0)
				{
					idle_timer_started = true;
					idle_timer.Start();
				}

				if (idle_timer_started && idle_timer.Elapsed() > 400)
				{
					idle_timer_started = false;
					skip = true;
				}
			}
			else
			{
				static bool skip_next_hit = false;
				if (target_hurttime > 0)
					skip_next_hit = true;

				if (skip_next_hit)
				{
					if (target_hurttime < target_hurttime_prev && target_hurttime < 4)
					{
						skip = false;
						skip_next_hit = false;
					}
				}

				target_hurttime_prev = target_hurttime;
				if (blockedlmb)
					UnblockClicks();

				Sleep(1);
				return;
			}
		}

		target_hurttime_prev = target_hurttime;

		// update combo and in fight vars 
		CheckInFight(local_player.hurttime, target_hurttime);

		if (
			!in_fight ||
			combo >= Criticals::combo_detect_hit_threshold
			)
		{
			if (blockedlmb)
				UnblockClicks();

			return;
		}

		//std::cout << "COMBOCOUNTER: " << combo << " giving:" << giving_combo << " receiving:" << getting_combod << std::endl;

		// check for velocity
		constexpr double motionYMax = 0.345375;
		constexpr double motionYMin = -0.44749789698341763;
		// holds right mouse down time
		static Utils::Timer rmdown_timer;

		double percentage = 0;
		double motion_down_negative = (motion_down - 100) * -1;

		if (local_player.motionY > 0)
		{
			// only do something when motion_down setting is lower then 100 
			// if its higher we want to only start block hitting when player velocity is going down
			if (motion_down < 100)
			{
				percentage = (smooth_y - hit_start_y) / (hit_max_y - hit_start_y) * 100;
				if (percentage >= motion_down)
				{
					if (!blockedlmb)
						BlockClicks();

					rmdown_timer.Start();
					blockedlmb = true;
				}
			}
		}
		else
		{
			percentage = (smooth_y - hit_max_y) / (hit_max_y - hit_start_y) * 100;

			if (motion_down > 100)
			{
				if (percentage <= motion_down_negative && percentage > motion_release)
				{
					if (!blockedlmb)
					{
						BlockClicks();
						rmdown_timer.Start();
					}

					blockedlmb = true;
				}
			}

			if (percentage <= Criticals::motion_release)
			{
				if (blockedlmb)
					UnblockClicks();

				blockedlmb = false;
			}
		}

		if (blockedlmb && rmdown_timer.Elapsed<std::chrono::milliseconds>() > 400)
		{
			UnblockClicks();
			blockedlmb = false;
		}
	}

}