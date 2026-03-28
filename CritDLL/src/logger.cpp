#include "pch.h"

#include <shlobj_core.h>

#include "logger.h"
#include "utils.h"

Logger::Logger()
{
#ifdef ALLOCATE_CONSOLE
	bool failed_to_alloc_console = false;
	DWORD alloc_console_res = 0;
	if (!AllocConsole())
	{
		failed_to_alloc_console = true;
		alloc_console_res = GetLastError();
	}

	freopen_s(reinterpret_cast<FILE**>(stdin), "CONIN$", "r", stdin);
	freopen_s(reinterpret_cast<FILE**>(stdout), "CONOUT$", "w", stdout);
	freopen_s(reinterpret_cast<FILE**>(stderr), "CONERR$", "w", stderr);

	m_hstdout = GetStdHandle(STD_OUTPUT_HANDLE);
	m_isConsoleClosed = false;
#endif 

	// create log file in the documents folder
	m_logFile.open((Utils::GetDocumentsFolder() / "logdll.txt").string().c_str(), std::fstream::out);

	// log the date in the beginning
	LogToFile(GetDateStr("%Y %d %b \n"));

#ifdef ALLOCATE_CONSOLE
	if (failed_to_alloc_console)
	{
		LogToFile(FormatStr("[Logger] Failed to allocate console: {}", alloc_console_res));
	}
#endif 
}

Logger::~Logger()
{
	DisposeLogger();
}

void Logger::DisposeLogger()
{
	if (m_logFile.is_open())
		m_logFile.close();

#ifdef ALLOCATE_CONSOLE

	if (m_isConsoleClosed)
		return;

	fclose(stdin);
	fclose(stdout);
	fclose(stderr);

	CloseHandle(m_hstdout);
	m_hstdout = nullptr;

	FreeConsole();

	m_isConsoleClosed = true;
#endif 

}

std::string Logger::GetDateStr(std::string_view format)
{
	std::ostringstream ss;
	std::string time;

	auto t = std::time(nullptr);
	tm newtime{};

#ifdef _WIN32
	localtime_s(&newtime, &t);
#else
	localtime_r(&t, &newtime);
#endif

	ss << std::put_time(&newtime, format.data());
	return ss.str();
}

void Logger::LogToFile(const std::string_view str)
{
	m_logFile << str << std::endl;
}

