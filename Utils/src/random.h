#pragma once

#include <random>

static inline std::random_device rd;
static inline std::mt19937 re(rd());

inline int random_int(int a, int b)
{
	return std::uniform_int_distribution<int>(a, b)(re);
}

inline float random_float(float a, float b)
{
	return std::uniform_real_distribution<float>(a, b)(re);
}
