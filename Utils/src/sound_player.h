#pragma once

#include <vector>
#include <mutex>
#include <thread>
#include <condition_variable>
#include <atomic>
#include <unordered_map>
#include <filesystem>
#include <windows.h>
#include <mmeapi.h>

// non owning buffer for the sound 
struct SoundBuffer
{
	void* buf = nullptr;
	DWORD size = 0;
};

// play sound using mmeapi
class SoundPlayer
{
public:
	SoundPlayer();
	~SoundPlayer();

public:
	int volume_percentage = 0;
	bool use_custom_device = false;
	bool randomize_volume = false;
	int volume_percentage_min = 0;
	int volume_percentage_max = 0;
	
	static bool GetAllOutputDevices(std::vector<std::string>& vec);
	static void GetAllCompatibleSounds(std::vector<std::filesystem::path>& vec);

	void StartThread();
	void StopThread();
	bool IsThreadAlive() const;

	void LoadSound(const std::filesystem::path& sound_file);
	bool UnloadSound(const std::filesystem::path& sound_file);

	// play sound by given sound file
	void TriggerSoundPlay(const char* sound_file);

	bool SetDeviceID(uint32_t id);
	uint32_t GetDeviceID() const;

private:
	// returns allocated sound buffer 
	SoundBuffer LoadAudioBlockNew(std::filesystem::path sound_file);

	void WriteAudioBlock();
	void Thread();
	void Reset();
	bool PlaySound();

	HWAVEOUT m_hWaveOut = {};
	WAVEFORMATEX m_format = {};
	WAVEHDR m_header{};

	bool m_play = false;
	bool m_resetWaveOut = false;
	std::thread m_thread;
	std::atomic_bool m_threadFlag = false;
	std::condition_variable m_cv;
	std::mutex m_mutex;

	SoundBuffer* m_currentSoundBuf = nullptr;
	std::unordered_map<std::string, SoundBuffer> m_soundBuffers;
	DWORD m_vol = 0xFFFF;
	uint32_t m_devID = 0;
};
