#pragma once

#define ENABLE_LOGGING

#include "spdlog/sinks/basic_file_sink.h"

#include "ipc.h"

#include <filesystem>

// Whether initalization was successful
inline bool g_is_running = false;

// Whether authentication was successful (temp)
inline bool g_is_verified = true;

// Whether the dll is injected in process
inline bool is_dll_injected = false;

// DLL things
inline Utils::IPC ipc;
inline std::filesystem::path dll_path;

// Logger
inline std::shared_ptr<spdlog::logger> logger = nullptr;

// Initialize program 
bool Init();

// Update info to dll
void UpdateIPC();

// Program main loop
void Run();

// Program clean up
void Exit();

inline const char* app_version = "v0.1";

std::string TimeToStr(std::filesystem::file_time_type time, std::string_view format);

#ifdef ENABLE_LOGGING
#define STRIKE_LOG(...) logger->info(__VA_ARGS__)
#define STRIKE_TRACE(...) logger->trace(__VA_ARGS__)
#define STRIKE_ERROR(...) logger->error(__VA_ARGS__)
#define STRIKE_WARN(...) logger->warn(__VA_ARGS__)
#define STRIKE_DEBUG(...) logger->debug(__VA_ARGS__)
#else 
#define STRIKE_LOG(...) 
#define STRIKE_TRACE(...) 
#define STRIKE_ERROR(...) 
#define STRIKE_WARN(...) 
#define STRIKE_DEBUG(...) 
#endif 