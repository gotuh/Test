#pragma once
#include "pch.h"
#include "utils.h"

namespace Utils
{
	std::filesystem::path GetDocumentsFolder()
	{
		CHAR documents[MAX_PATH];
		HRESULT res = SHGetFolderPathA(nullptr, CSIDL_PERSONAL, nullptr, SHGFP_TYPE_CURRENT, documents);
		if (res == S_OK)
			return documents;

		return {};
	}

	std::filesystem::path GetExePath()
	{
		char path[MAX_PATH];
		GetModuleFileNameA(NULL, path, MAX_PATH);
		return std::filesystem::path(path).parent_path();
	}

	std::vector<std::filesystem::path> GetFilesWithExt(const std::filesystem::path& path, std::string_view extension)
	{
		std::vector<std::filesystem::path> files;
		for (auto& entry : std::filesystem::directory_iterator(path))
		{
			if (entry.path().extension() == extension)
				files.emplace_back(entry.path());
		}

		return files;
	}

	std::vector<std::string> SplitString(const std::string& s, char delimiter) 
	{
		std::vector<std::string> result;
		std::stringstream ss(s);
		std::string item;

		while (getline(ss, item, delimiter))
			result.push_back(item);
		
		return result;
	}

	void GetWindowCenter(HWND hwnd, POINT& center)
	{
		RECT clientRect;
		POINT topLeft = { 0, 0 };
		POINT bottomRight;

		GetClientRect(hwnd, &clientRect);

		bottomRight.x = clientRect.right;
		bottomRight.y = clientRect.bottom;

		// convert to screen coordinates
		ClientToScreen(hwnd, &topLeft);
		ClientToScreen(hwnd, &bottomRight);

		center.x = (topLeft.x + bottomRight.x) / 2;
		center.y = (topLeft.y + bottomRight.y) / 2;
	}

}
