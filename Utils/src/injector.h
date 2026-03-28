///
/// Manual map injector from: https://github.com/TheCruZ/Simple-Manual-Map-Injector
/// 

#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <iostream>
#include <fstream>
#include <TlHelp32.h>
#include <cstdio>
#include <string>
#include <filesystem>
#include <functional>
#include "injector.h"

using f_LoadLibraryA = HINSTANCE(WINAPI*)(const char* lpLibFilename);
using f_GetProcAddress = FARPROC(WINAPI*)(HMODULE hModule, LPCSTR lpProcName);
using f_DLL_ENTRY_POINT = BOOL(WINAPI*)(void* hDll, DWORD dwReason, void* pReserved);

#ifdef _WIN64
using f_RtlAddFunctionTable = BOOL(WINAPIV*)(PRUNTIME_FUNCTION FunctionTable, DWORD EntryCount, DWORD64 BaseAddress);
#endif

struct MANUAL_MAPPING_DATA
{
	f_LoadLibraryA pLoadLibraryA;
	f_GetProcAddress pGetProcAddress;
#ifdef _WIN64
	f_RtlAddFunctionTable pRtlAddFunctionTable;
#endif
	BYTE* pbase;
	HINSTANCE hMod;
	DWORD fdwReasonParam;
	LPVOID reservedParam;
	BOOL SEHSupport;
};

inline std::string inject_status;

bool ManualMapInject(DWORD pid, const std::filesystem::path& dll_path, std::function<void(const std::string&)> callback);

bool StandardInject(DWORD pid, const std::filesystem::path& dll_path, std::function<void(const std::string&)> callback);
