#pragma once

namespace Utils
{
	std::filesystem::path GetDocumentsFolder();

	std::filesystem::path GetExePath();

	std::vector<std::filesystem::path> GetFilesWithExt(const std::filesystem::path& path, std::string_view extension);

	std::vector<std::string> SplitString(const std::string& s, char delimiter);

	void GetWindowCenter(HWND hwnd, POINT& center);
}
