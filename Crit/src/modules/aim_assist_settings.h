#pragma once

namespace AimAssist
{
	inline bool enabled = true;

	inline int key = 0;
	inline int min_blocks = 1;
	inline int max_blocks = 6;
	inline int fov = 150;

	// pixels per tick of mouse assist
	inline float speed_min = 5.f;
	inline float speed_max = 15.f;

	inline bool weapons_only = false;
	inline bool sprint_only = false;
	inline bool ignore_invisible = false;
	inline bool ignore_behind_blocks = false;
	inline bool on_click = true; // only assist when mouse button held
	inline bool break_blocks = false; // disable when breaking blocks

	// delay before aim assist activates when a target first enters FOV
	inline int first_reaction_delay_ms = 200;

	// ±random speed variation applied to assist speed each ~150ms
	inline float speed_random_delta = 2.f;

	// smoothness: 0 = snappy, higher = smoother (power-curve deceleration near target)
	inline float smoothness = 0.5f;

	// multipoint: 0 = aim at center of hitbox, 100 = aim at closest edge
	// randomized between min and max periodically for human-like variation
	inline int min_multipoint = 0;
	inline int max_multipoint = 100;

	// min FOV: only aim if target angle > min_fov/2 (dead zone around crosshair)
	inline int min_fov = 0;

	// lock duration: how long (ms) the aim assist stays active once engaged
	inline double lock_duration_ms = 500.0;

	// cooldown: how long (ms) to wait after lock expires before re-engaging
	inline double cooldown_ms = 200.0;

	// deviation: human-like wobble applied to aim path
	inline float deviation_yaw = 0.5f;        // horizontal wobble amplitude (pixels)
	inline float deviation_pitch = 0.3f;       // vertical wobble amplitude (pixels)
	inline float artificial_elevation = 1.0f;  // how aggressively deviation changes direction
}