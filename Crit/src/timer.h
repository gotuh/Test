#pragma once

#include <chrono>

// Simple timer class to get intervals 
class Timer
{
public:
	using TClock = std::chrono::high_resolution_clock;

	// Reset begin punt
	void Start()
	{
		m_start = TClock::now();
	}

	template<typename T = double, typename TRatio = std::milli>
	std::chrono::duration<T, TRatio> Elapsed() const
	{
		return std::chrono::duration_cast<std::chrono::duration<T, TRatio>>(TClock::now() - m_start);
	}

private:
	std::chrono::time_point<TClock> m_start;

};
