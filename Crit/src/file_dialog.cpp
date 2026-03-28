#include "file_dialog.h"

#include <ShlObj.h>

namespace fs = std::filesystem;

int CALLBACK ProjectBrowseFolderCallback(HWND hwnd, UINT msg, LPARAM lparam, LPARAM lpdata);

std::string ExtensionsToStr(const std::vector<std::string>& file_extensions)
{
	std::string formatted; 
	for (const std::string& s : file_extensions)
		formatted += s + " (*" + s + ")\0*" + s + "\0";

	formatted += '\0';
	return formatted;
}

fs::path GetPathDialog(std::string_view title, const fs::path& path)
{
	BROWSEINFOA bi = { 0 };
	bi.lpszTitle = title.data();
	bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
	bi.lpfn = ProjectBrowseFolderCallback;
	bi.lParam = (LPARAM)path.string().data();
	auto item = SHBrowseForFolderA(&bi);

	char selected_path[MAX_PATH]{};

	if (item != NULL)
	{
		SHGetPathFromIDListA(item, selected_path);
		return selected_path;
	}
}

fs::path GetPathFile(const fs::path& path, const std::vector<std::string>& file_types)
{
	std::string file_type_filter = ExtensionsToStr(file_types);

	OPENFILENAMEA ofn = { 0 };
	char selected_file[MAX_PATH]{};
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = NULL;
	ofn.lpstrFile = selected_file;
	ofn.nMaxFile = MAX_PATH;
	ofn.lpstrFilter = file_type_filter.data();
	ofn.lpstrInitialDir = path.string().c_str();

	if (!GetOpenFileNameA(&ofn))
		return "";

	return ofn.lpstrFile;
}

std::filesystem::path SaveFileDialog(const std::filesystem::path& path, std::string_view default_file_name)
{
	OPENFILENAMEA ofn = { 0 };
	char selected_file[MAX_PATH]{};
	strcpy_s(selected_file, MAX_PATH, default_file_name.data());
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = NULL;
	ofn.lpstrFile = selected_file;
	ofn.nMaxFile = MAX_PATH;
	ofn.lpstrInitialDir = path.string().c_str();

	if (!GetSaveFileNameA(&ofn))
		return "";

	return ofn.lpstrFile;
}

int ProjectBrowseFolderCallback(HWND hwnd, UINT msg, LPARAM lparam, LPARAM lpdata)
{
	if (msg == BFFM_INITIALIZED)
	{
		LPCTSTR path = reinterpret_cast<LPCTSTR>(lpdata);
		SendMessage(hwnd, BFFM_SETSELECTION, true, (LPARAM)path);
	}
	return 0;
}
