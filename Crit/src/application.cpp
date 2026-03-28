#include "application.h"

#include "configuration.h"
#include "input.h"
#include "window.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <iostream>
#include <DbgHelp.h>

#include "windump.h" // UnhandledExceptionHandler

#include "utils.h"
#include "ipc.h"

namespace fs = std::filesystem;

bool Init()
{
	// init logger 
	fs::path documents_path = Utils::GetDocumentsFolder();

	try
	{
		if (documents_path.empty())
			logger = spdlog::basic_logger_mt("logger", "log.txt");
		else
			logger = spdlog::basic_logger_mt("logger", (documents_path / "log.txt").string());
	}
	catch (const spdlog::spdlog_ex& e)
	{
		std::cout << "Failed to create logger: " << e.what() << std::endl;
		system("pause");
		return false;
	}

	// Create a crash dump file 
	SetUnhandledExceptionFilter(Utils::UnhandledExceptionHandler);

	// Update DLL Path
	std::cout << "[Init] Exe path: " << Utils::GetExePath().string() << std::endl;
	dll_path = Utils::GetExePath() / "CritDLL.dll";
	std::cout << "[Init] Looking for DLL at: " << dll_path.string() << std::endl;
	if (!fs::exists(dll_path))
	{
		std::cout << "[Init] CritDLL.dll not found at default path, searching..." << std::endl;
		dll_path = "";

		fs::file_time_type last_written_file;

		// Find newest dll
		for (const auto& entry : fs::directory_iterator(Utils::GetExePath()))
		{
			if (entry.path().filename().string().find("CritDLL") != std::string::npos
				&& entry.path().extension() == ".dll")
			{
				std::cout << "[Init] Found candidate DLL: " << entry.path().string() << std::endl;
				if (last_written_file < entry.last_write_time())
				{
					dll_path = entry.path();
					last_written_file = entry.last_write_time();
				}
			}
		}
	}

	if (dll_path.empty())
		std::cout << "[Init] WARNING: No CritDLL.dll found!" << std::endl;
	else
		std::cout << "[Init] Using DLL: " << dll_path.string() << std::endl;

	//logger->set_level(spdlog::level::trace);

	STRIKE_LOG("Creating window");

	if (!WindowCreate())
		return false;

	STRIKE_LOG("Init keybind config");
	Config::InitKeyConfig();

	STRIKE_LOG("Init config vars");
	Config::InitConfigVars();

	// Keep console visible for debug output
	// Users can see injection status and errors in the console window
	g_is_running = true;

	return true;
}

void UpdateIPC()
{
	void* ptr = ipc.GetMappedData();
	if (!ptr)
		return;

	std::string settings = Config::SaveConfig();
	settings += "END";

	if (settings.length() + 1 < Utils::IPC::buf_size)
		memcpy(ptr, settings.c_str(), settings.length() + 1);
}

void Run()
{
	while (g_is_running)
	{
		WindowRender();
		Input::Update();

		UpdateIPC();
	}
}

void Exit()
{
	STRIKE_LOG("Closing");

	g_is_running = false;

	WindowDestroy();

}

std::string TimeToStr(fs::file_time_type time, std::string_view format)
{
	auto ttcast = std::chrono::time_point_cast<std::chrono::system_clock::duration>(time - fs::file_time_type::clock::now() + std::chrono::system_clock::now());

	std::time_t tt = std::chrono::system_clock::to_time_t(ttcast);
	tm newTime{};
	localtime_s(&newTime, &tt);

	std::stringstream ss;
	ss << std::put_time(&newTime, format.data());
	return ss.str();
}
