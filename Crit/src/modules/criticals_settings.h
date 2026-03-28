#pragma once

namespace Criticals
{
	inline bool enabled = false;

	inline int key = 0;
	inline int combo_detect_hit_threshold = 2;
	inline double motion_down = 90;
	inline double motion_release = -10;
	inline bool block_lmb = false;
	inline bool block_hit = true;
	inline bool rmb_disable = true;
	inline bool disable_on_first_hit = true;
}