#pragma once

#include <string>
#include <filesystem>

// opens the get path dialog which 
std::filesystem::path GetPathDialog(std::string_view title, const std::filesystem::path& path);

// opens the get file dialog which 
std::filesystem::path GetPathFile(const std::filesystem::path& path, const std::vector<std::string>& file_types);

std::filesystem::path SaveFileDialog(const std::filesystem::path& path, std::string_view default_file_name);
