#pragma once

#include <vector>
#include <functional>
#include <string_view>
#include <filesystem>
#include <cassert>

namespace Config
{
	struct KeyAction
	{
		const char* name;
		int key;
		std::function<void()> action;
	};

	struct ConfigFile
	{
		std::filesystem::path path;
		std::filesystem::file_time_type last_write;
	};

	template<typename T>
	struct SettingVar
	{
		std::string name;
		T& var;
	};

	inline const char* config_extension = ".config";
	inline ConfigFile loaded_config{};
	inline size_t loaded_config_index = -1;

	inline std::vector<KeyAction> key_binds;
	inline std::vector<ConfigFile> available_configs;

	template<typename T>
	inline std::vector<SettingVar<T>> registered_vars;

	template<typename T>
	void RegisterSetting(const std::string& name, T& var)
	{
		for (const SettingVar<T>& v : registered_vars<T>)
			if (v.name == name)
				assert(false && "Settings with same name found");

		registered_vars<T>.push_back(SettingVar<T>{name, var});
	}

	void FindAvailableConfigs();

	bool LoadConfig(std::filesystem::path& path);
	bool SaveConfig(std::filesystem::path& out_path);
	std::string SaveConfig();

	// Sets up the key_binds variable with default values
	// needs to be called before using key_binds
	void InitKeyConfig();

	void InitConfigVars();

	bool SetKey(std::string_view name, int key);

	// returns the Keyaction by the given name, if none were found returns nullptr
	KeyAction* GetKey(std::string_view name);
}