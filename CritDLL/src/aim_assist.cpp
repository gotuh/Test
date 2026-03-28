#include "pch.h"
#include "aim_assist.h"

#include "vars_updater.h"

#include "math_utils.h"
#include "main.h"
#include "timer.h"
#include "random.h"
#include "utils.h"
#include "timer_sleep.h"
#include "mc/mc.h"
#include "mc/world.h"

#include "Hooks/wglswapbuffers.h" // to get window dimensions

namespace AimAssist
{

static POINT middle;

static std::atomic<Vec2> assisted_delta;
static std::atomic<Vec3d> local_position;
static std::atomic<Vec3d> target_position;
static std::atomic<float> local_yaw;
static std::atomic<float> local_pitch;

static std::atomic_bool target_valid = false;
static std::atomic_bool thread_flag = false;

static void ApplyMouseDelta(const Vec2i& d)
{
	// Accumulate delta for the raw input hook to consume.
	// The hook fires whenever the user moves the mouse, adding our delta
	// on top of their movement. This is how aim assists work — they augment
	// existing mouse movement rather than moving independently.
	pending_dx.fetch_add(d.x, std::memory_order_relaxed);
	pending_dy.fetch_add(d.y, std::memory_order_relaxed);
}

static Vec3d GetAimPoint(const Vec3d& local_pos, const Vec3d& target_pos)
{
	BBoxd playerbb(
		{ target_pos.x - 0.3, target_pos.y - 1.6, target_pos.z - 0.3 },
		{ target_pos.x + 0.3, target_pos.y + 0.2, target_pos.z + 0.3 });

	Vec3d closest = Utils::GetClosestPoint(playerbb, local_pos);

	// Multipoint: randomize between min and max periodically
	static float effective_multipoint = (float)max_multipoint;
	static Utils::Timer multipoint_timer;
	if (multipoint_timer.Elapsed<std::chrono::milliseconds>() >= 200.f)
	{
		effective_multipoint = random_float((float)min_multipoint, (float)max(min_multipoint, max_multipoint));
		multipoint_timer.Start();
	}

	float t = effective_multipoint / 100.f;
	if (t >= 1.f)
		return closest;

	Vec3d center = {
		(playerbb.min.x + playerbb.max.x) * 0.5,
		(playerbb.min.y + playerbb.max.y) * 0.5,
		(playerbb.min.z + playerbb.max.z) * 0.5
	};

	return Vec3d{
		std::lerp(center.x, closest.x, (double)t),
		std::lerp(center.y, closest.y, (double)t),
		std::lerp(center.z, closest.z, (double)t)
	};
}

static Vec2 GetAssistDelta(float yaw_diff, float pitch_diff)
{
	Vec2 result { 0, 0 };
	float abs_yaw = abs(yaw_diff);

	// Time-based scaling: makes speed independent of tick rate.
	// The tick thread may run at 200Hz or 1000Hz — this normalizes
	// all speed values to a 5ms (200Hz) reference so behavior is identical.
	static auto last_tick_time = std::chrono::high_resolution_clock::now();
	auto now = std::chrono::high_resolution_clock::now();
	float dt = std::chrono::duration<float>(now - last_tick_time).count();
	last_tick_time = now;
	float tick_scale = min(dt / 0.005f, 3.f); // normalize to 5ms, cap for first call/lag

	// Scale base strength by angular distance to target
	float t = min(abs_yaw / 80.f, 1.f);
	float base_strength = std::lerp(speed_min, speed_max, t);

	// Smoothness: deceleration zone that scales with the smoothness value
	// smoothness 0 = constant speed (snappy), higher = wider decel zone (smoother)
	// Within the decel zone, speed scales linearly from 0 to base_strength
	float decel_zone = smoothness * 40.f;
	float strength;
	if (decel_zone < 0.01f)
	{
		strength = base_strength;
	}
	else
	{
		float decel_t = min(abs_yaw / decel_zone, 1.f);
		strength = decel_t * base_strength;
	}

	// Speed randomizer: add +/-speed_random_delta variation, re-randomized every ~150ms
	// Scaled by proximity so randomness fades out near the target
	static float random_speed_offset = 0.f;
	static Utils::Timer random_retrigger_timer;
	if (random_retrigger_timer.Elapsed<std::chrono::milliseconds>() >= 150.f)
	{
		random_speed_offset = random_float(-speed_random_delta, speed_random_delta);
		random_retrigger_timer.Start();
	}
	float random_scale = min(abs_yaw / 10.f, 1.f);
	strength = max(0.f, strength + random_speed_offset * random_scale);

	// Apply time-based scaling
	strength *= tick_scale;

	// Deviation: human-like wobble on both yaw and pitch axes
	// deviation_yaw/pitch control amplitude, artificial_elevation controls aggressiveness
	static float dev_current_x = 0.f;
	static float dev_current_y = 0.f;
	static float dev_target_x = 0.f;
	static float dev_target_y = 0.f;
	static Utils::Timer dev_timer;

	float dev_change_ms = max(30.f, 200.f - artificial_elevation * 35.f);
	if (dev_timer.Elapsed<std::chrono::milliseconds>() >= dev_change_ms)
	{
		dev_target_x = random_float(-deviation_yaw, deviation_yaw);
		dev_target_y = random_float(-deviation_pitch, deviation_pitch);
		dev_timer.Start();
	}

	float dev_lerp = 0.08f + artificial_elevation * 0.04f;
	dev_current_x += (dev_target_x - dev_current_x) * dev_lerp;
	dev_current_y += (dev_target_y - dev_current_y) * dev_lerp;

	// Deviation fades near target
	float dev_proximity = min(abs_yaw / 8.f, 1.f);
	float dev_x = dev_current_x * dev_proximity * tick_scale;
	float dev_y = dev_current_y * dev_proximity * tick_scale;

	// Accumulate fractional pixels to avoid losing sub-pixel movement
	static float accum_x = 0.f;
	static float accum_y = 0.f;
	if (abs_yaw < 0.3f) { accum_x = 0.f; accum_y = 0.f; } // dead zone
	float desired_x = (yaw_diff < 0) ? -strength : strength;
	accum_x += desired_x + dev_x;
	accum_y += dev_y;

	int dx = (int)round(accum_x);
	accum_x -= dx;
	int dy = (int)round(accum_y);
	accum_y -= dy;

	result.x = (float)dx;
	result.y = (float)dy;

	ApplyMouseDelta(Vec2i{ dx, dy });

	return result;
}

static void OnTick()
{
	while (thread_flag)
	{
		if (!target_valid)
		{
			Sleep(1);
			continue;
		}

		// get diff to enemy
		Vec3d aim_point = GetAimPoint(local_position, target_position);
		Utils::Rotation rot = Utils::GetAngles(local_position, aim_point);

		float yaw_diff = Utils::WrapTo180(-(local_yaw - rot.yaw));
		float pitch_diff = Utils::WrapTo180(-(local_pitch - rot.pitch));

		yaw_d = yaw_diff;

		assisted_delta.store(GetAssistDelta(yaw_diff, pitch_diff));

		PreciseSleep(0.001); // 1ms tick interval (~1000Hz?)
	}
}

static std::thread tick_thread;
void Init()
{
	thread_flag = true;
	tick_thread = std::thread(OnTick);
}

void Close()
{
	thread_flag = false;
	if (tick_thread.joinable())
		tick_thread.join();
}

void Update(JNIEnv* env)
{
	// Reaction delay & lock/cooldown state
	static bool was_aiming = false;
	static Utils::Timer reaction_timer;
	static enum class LockState { READY, LOCKED, COOLDOWN } lock_state = LockState::READY;
	static Utils::Timer lock_timer;
	bool prev_was_aiming = was_aiming;
	was_aiming = false;

	target_valid = false;

	// Debug: track which condition blocks aim assist
	static int dbg_counter = 0;
	static int dbg_reason_disabled = 0;
	static int dbg_reason_not_foreground = 0;
	static int dbg_reason_not_swinging = 0;
	static int dbg_reason_inventory = 0;
	static int dbg_reason_no_weapon = 0;
	static int dbg_reason_not_sprinting = 0;
	static int dbg_reason_breaking = 0;
	static int dbg_reason_no_target = 0;
	static int dbg_reason_passed = 0;
	dbg_counter++;

	// Log every ~3 seconds
	if (dbg_counter % 3000 == 0)
	{
		const PlayerEntityEx& lp = vars_updater::GetLocalPlayer();
		STRIKE_LOG("[AA Debug] Last 3000 ticks: disabled={} !foreground={} !swing={} inventory={} no_weapon={} !sprint={} breaking={} no_target={} PASSED={}",
			dbg_reason_disabled, dbg_reason_not_foreground, dbg_reason_not_swinging,
			dbg_reason_inventory, dbg_reason_no_weapon, dbg_reason_not_sprinting,
			dbg_reason_breaking, dbg_reason_no_target, dbg_reason_passed);
		STRIKE_LOG("[AA Debug] yaw={:.1f} pitch={:.1f} pos={:.1f},{:.1f},{:.1f} swing={} players={} pending_dx={} pending_dy={}",
			lp.yaw, lp.pitch, lp.position.x, lp.position.y, lp.position.z,
			lp.is_swinging, vars_updater::GetPlayers().size(),
			pending_dx.load(), pending_dy.load());
		{
			HWND fg = GetForegroundWindow();
			DWORD fg_pid = 0;
			GetWindowThreadProcessId(fg, &fg_pid);
			STRIKE_LOG("[AA Debug] Hooks::hwnd={} foreground={} fg_pid={} our_pid={} same={}",
				(void*)Hooks::hwnd, (void*)fg, fg_pid, GetCurrentProcessId(), (fg_pid == GetCurrentProcessId()));
		}
		dbg_reason_disabled = 0;
		dbg_reason_not_foreground = 0;
		dbg_reason_not_swinging = 0;
		dbg_reason_inventory = 0;
		dbg_reason_no_weapon = 0;
		dbg_reason_not_sprinting = 0;
		dbg_reason_breaking = 0;
		dbg_reason_no_target = 0;
		dbg_reason_passed = 0;
	}

	if (!enabled)
	{
		dbg_reason_disabled++;
		return;
	}

	{
		DWORD fg_pid = 0;
		GetWindowThreadProcessId(GetForegroundWindow(), &fg_pid);
		if (fg_pid != GetCurrentProcessId())
		{
			dbg_reason_not_foreground++;
			return;
		}
	}

	const PlayerEntityEx& local_player = vars_updater::GetLocalPlayer();

	if (on_click && !(GetAsyncKeyState(VK_LBUTTON) & 0x8000))
	{
		dbg_reason_not_swinging++;
		return;
	}

	if (MC::IsInInventory(env))
	{
		dbg_reason_inventory++;
		return;
	}

	if (weapons_only)
	{
		auto pos = local_player.held_item.find("sword");
		if (pos == std::string::npos)
		{
			// Immediately clear any pending aim deltas when switching to non-weapon
			pending_dx.store(0, std::memory_order_relaxed);
			pending_dy.store(0, std::memory_order_relaxed);
			dbg_reason_no_weapon++;
			return;
		}
	}
	if (sprint_only)
	{
		if (!local_player.sprinting)
		{
			dbg_reason_not_sprinting++;
			return;
		}
	}
	if (break_blocks)
	{
		if (MC::GetMouseOverType(env) == MC::MOUSE_OVER::BLOCK)
		{
			dbg_reason_breaking++;
			return;
		}
	}

	const std::vector<PlayerEntity>& players = vars_updater::GetPlayers();

	bool found_target = false;
	Vec3d found_position{};

	for (const PlayerEntity& player : players)
	{
		if (ignore_invisible)
			if (player.invisible)
				continue;

		float dist = player.position.dist(local_player.position);

		if (dist < (float)AimAssist::min_blocks || dist > (float)AimAssist::max_blocks)
			continue;

		float yaw_diff = abs(Utils::WrapTo180(-(local_player.yaw - Utils::GetAngles(local_player.position, player.position).yaw)));

		if (yaw_diff > AimAssist::fov / 2.f)
			continue;

		if (yaw_diff < AimAssist::min_fov / 2.f)
			continue;

		found_target = true;
		found_position = player.position;

		break;
	}

	if (!found_target)
	{
		dbg_reason_no_target++;
		return;
	}

	dbg_reason_passed++;

	// All conditions passed and target found — mark as aiming this frame
	was_aiming = true;

	// If we weren't aiming last frame, restart the reaction delay timer
	if (!prev_was_aiming)
		reaction_timer.Start();

	if (reaction_timer.Elapsed<std::chrono::milliseconds>() < (float)first_reaction_delay_ms)
		return;

	// Lock duration & cooldown state machine:
	// READY -> target found -> LOCKED (aim active for lock_duration_ms)
	// LOCKED -> lock expires -> COOLDOWN (aim off for cooldown_ms)
	// COOLDOWN -> cooldown expires -> READY (can re-engage)
	// lock_duration_ms=0 means unlimited (no lock cycling)
	if (lock_state == LockState::COOLDOWN)
	{
		if (lock_timer.Elapsed<std::chrono::milliseconds>() >= cooldown_ms)
			lock_state = LockState::READY;
		else
			return;
	}

	if (lock_state == LockState::READY)
	{
		lock_state = LockState::LOCKED;
		lock_timer.Start();
	}

	if (lock_state == LockState::LOCKED && lock_duration_ms > 0.0)
	{
		if (lock_timer.Elapsed<std::chrono::milliseconds>() >= lock_duration_ms)
		{
			lock_state = LockState::COOLDOWN;
			lock_timer.Start();
			return;
		}
	}

	target_valid = true;
	target_position = found_position;

	local_yaw = local_player.yaw;
	local_pitch = local_player.pitch;
	local_position = local_player.position;

	// get locked cursor position
	Utils::GetWindowCenter(Hooks::hwnd, middle);
}

void Draw(ImDrawList* draw)
{
}

}
