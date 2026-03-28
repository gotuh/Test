#pragma once

#define ENABLE_LOGGING 

#include "jni.h"
#include "jvmti.h"
#include "ipc.h"
#include "logger.h"

inline std::unique_ptr<Logger> logger = nullptr;

inline HMODULE module_handle;

inline JavaVM* jvm = nullptr;
inline jvmtiEnv* jvmti_env = nullptr;
inline JNIEnv* env_main = nullptr;

inline std::atomic_bool is_running = false;

DWORD WINAPI Init();

void UpdateSettings(Utils::IPC& ipc);

void CleanUp();

#ifdef ENABLE_LOGGING
#define STRIKE_LOG(...) logger->LogDebug(__VA_ARGS__, nullptr)
#define STRIKE_TRACE(...) logger->LogDebug(__VA_ARGS__, nullptr)
#define STRIKE_ERROR(...) logger->LogError(__VA_ARGS__, nullptr)
#define STRIKE_WARN(...) logger->LogDebug(__VA_ARGS__, nullptr)
#define STRIKE_DEBUG(...) logger->LogDebug(__VA_ARGS__, nullptr)
#else 
#define STRIKE_LOG(...) 
#define STRIKE_TRACE(...) 
#define STRIKE_ERROR(...) 
#define STRIKE_WARN(...) 
#define STRIKE_DEBUG(...) 
#endif 