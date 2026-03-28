#include "pch.h"
#include "sound_player.h"

#include "random.h"
#include "utils.h"

namespace fs = std::filesystem;

SoundPlayer::SoundPlayer()
{
	ZeroMemory(&m_format, sizeof(WAVEFORMATEX));
	m_format.wFormatTag = WAVE_FORMAT_PCM;
	m_format.nChannels = 2;
	m_format.wBitsPerSample = 16;
	m_format.nSamplesPerSec = 44100;
	m_format.nBlockAlign = m_format.nChannels * m_format.wBitsPerSample / 8;
	m_format.nAvgBytesPerSec = m_format.nSamplesPerSec * m_format.nBlockAlign;
	m_format.cbSize = 0;
}

SoundPlayer::~SoundPlayer()
{
	StopThread();

	for (auto& [name, sound_buf] : m_soundBuffers)
	{
		if (sound_buf.buf)
			free(sound_buf.buf);
	}
};

void SoundPlayer::StartThread()
{
	m_threadFlag = true;
	m_thread = std::thread{ &SoundPlayer::Thread, this };
}

void SoundPlayer::StopThread()
{
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		m_threadFlag = false;
	}

	m_cv.notify_one();

	if (m_thread.joinable())
		m_thread.join();
}

bool SoundPlayer::IsThreadAlive() const
{
	return m_threadFlag;
}

void SoundPlayer::LoadSound(const std::filesystem::path& sound_file)
{
	m_soundBuffers[sound_file.string()] = LoadAudioBlockNew(sound_file);
}

bool SoundPlayer::UnloadSound(const std::filesystem::path& sound_file)
{
	auto it = m_soundBuffers.find(sound_file.string());
	if (it != m_soundBuffers.end())
	{
		if (m_currentSoundBuf && m_currentSoundBuf->buf == it->second.buf)
			m_currentSoundBuf = nullptr;

		free(it->second.buf);
		m_soundBuffers.erase(it);

		return true;
	}
	
	return false;
	//LOG_ERRORF("[SoundPlayer] Can't unload file because it doesn't exist: %s", sound_file.c_str());
}

void SoundPlayer::TriggerSoundPlay(const char* sound_file)
{
	{
		std::lock_guard<std::mutex> lock(m_mutex);

		if (!use_custom_device)
		{
			PlaySoundA(sound_file, NULL, SND_FILENAME | SND_NODEFAULT | SND_ASYNC);
			return;
		}

		auto it = m_soundBuffers.find(sound_file);
		if (it == m_soundBuffers.end())
		{
			//LOG_ERRORF("[SoundPlayer] Sound can't be played because it hasn't been loaded: %s", sound_file.data());
			return;
		}

		m_currentSoundBuf = &(it->second);
		m_play = true;
	}

	m_cv.notify_one();
}

bool SoundPlayer::SetDeviceID(uint32_t id)
{
	MMRESULT res = waveOutOpen(&m_hWaveOut, id, &m_format, NULL, NULL, CALLBACK_NULL);
	if (res != MMSYSERR_NOERROR)
	{
		//LOG_ERRORF("[SoundPlayer] wave out open error: %d", res);
		return false;
	}

	m_devID = id;
	return true;
}

uint32_t SoundPlayer::GetDeviceID() const
{
	return m_devID;
}

bool SoundPlayer::GetAllOutputDevices(std::vector<std::string>& vec)
{
	vec.clear();
	for (uint32_t i = 0; i < waveOutGetNumDevs(); i++)
	{
		WAVEOUTCAPS wave;
		ZeroMemory(&wave, sizeof(WAVEOUTCAPS));
		if (waveOutGetDevCaps(i, &wave, sizeof(WAVEOUTCAPS)) != MMSYSERR_NOERROR)
			return false;

		char ch[32];
		char defaultChar = ' ';
		WideCharToMultiByte(CP_ACP, 0, wave.szPname, -1, ch, 32, &defaultChar, NULL);

		vec.emplace_back(ch);
	}
	return true;
}

void SoundPlayer::GetAllCompatibleSounds(std::vector<fs::path>& vec)
{
	vec.clear();
	vec = Utils::GetFilesWithExt(Utils::GetExePath(), ".wav");

	auto rawfiles = Utils::GetFilesWithExt(Utils::GetExePath(), ".raw");
	if (!rawfiles.empty())
		vec.insert(vec.end(), rawfiles.begin(), rawfiles.end());
}

SoundBuffer SoundPlayer::LoadAudioBlockNew(fs::path sound_file)
{
	HANDLE hFile = NULL;
	DWORD readBytes = 0;
	std::string s;
	SoundBuffer buffer;

	if (sound_file.string().find(Utils::GetExePath().string()) == std::string::npos)
	{
		sound_file = Utils::GetExePath() / sound_file;
	}

	if (sound_file.extension() == ".wav")
	{
		// get rid of the 44 bytes header,
		// #TODO: some .wav files have extra meta information. 

		if ((hFile = CreateFileA(sound_file.string().c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, NULL, NULL)) == INVALID_HANDLE_VALUE)
		{
			//LOG_ERRORF("[SoundPlayer] CreateFile Error: %ld", GetLastError());
			return buffer;
		}

		do {
			if ((buffer.size = GetFileSize(hFile, NULL) - 44) == 0)
				break;
			if ((buffer.buf = malloc(buffer.size)) == NULL)
				break;

			if (SetFilePointer(hFile, 44, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER)
			{
				//LOG_ERRORF("[SoundPlayer] SetFilePointer Error: %ld", GetLastError());
				break;
			}
			if (ReadFile(hFile, buffer.buf, buffer.size, &readBytes, NULL) == FALSE)
			{
				free(buffer.buf);
				buffer.size = 0;
				break;
			}
		} while (false);

		CloseHandle(hFile);
		return buffer;
	}

	if ((hFile = CreateFileA(sound_file.string().c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, NULL, NULL)) == INVALID_HANDLE_VALUE)
	{
		//LOG_ERRORF("[SoundPlayer] CreateFile Error: %ld", GetLastError());
		return buffer;
	}

	// this will allocate a whole block of memory for the file that gets written to the wave device.

	do {
		if ((buffer.size = GetFileSize(hFile, NULL)) == 0)
			break;
		if ((buffer.buf = malloc(buffer.size)) == NULL)
			break;
		if (ReadFile(hFile, buffer.buf, buffer.size, &readBytes, NULL) == FALSE)
			break;
	} while (false);

	CloseHandle(hFile);

	return buffer;
}

void SoundPlayer::WriteAudioBlock()
{
	ZeroMemory(&m_header, sizeof(WAVEHDR));
	m_header.dwBufferLength = m_currentSoundBuf->size;
	m_header.lpData = (LPSTR)m_currentSoundBuf->buf;

	waveOutPrepareHeader(m_hWaveOut, &m_header, sizeof(WAVEHDR));
	waveOutWrite(m_hWaveOut, &m_header, sizeof(WAVEHDR));
}

void SoundPlayer::Thread()
{
	while (m_threadFlag)
	{
		std::unique_lock<std::mutex> lock(m_mutex);
		m_cv.wait(lock,
			[&] 
			{ 
				return !m_threadFlag || (m_play); 
			});

		if (!m_threadFlag)
			break;

		if (randomize_volume)
			m_vol = 0xFFFF * random_int(volume_percentage_min, volume_percentage_max) / 100;
		else
			m_vol = 0xFFFF * volume_percentage / 100;

		PlaySound();

		m_play = false;
	}
}

void SoundPlayer::Reset()
{
	waveOutReset(m_hWaveOut);
	//waveOutClose(m_hWaveOut);
}

bool SoundPlayer::PlaySound()
{
	if (m_resetWaveOut)
		Reset();

	if (!m_currentSoundBuf || !m_currentSoundBuf->buf)
		return false;

	waveOutSetVolume(m_hWaveOut, MAKELONG(m_vol, m_vol));

	//if (!LoadAudioBlockNew())
	//	return false;

	WriteAudioBlock();

	m_currentSoundBuf = nullptr;
	m_resetWaveOut = true;

	return true;
}

