#include "configuration.h"

#include "application.h"
#include "modules/aim_assist_settings.h"

#include "window.h"
#include "ui/ui.h"
#include "imgui.h"
#include "nlohmann/json.hpp"
#include "utils.h"

#include <fstream>
#include <iostream>

namespace fs = std::filesystem;
using json = nlohmann::json;

namespace Config
{
	template<typename T>
	static json SerializeVars()
	{
		json data = json::object();

		for (const SettingVar<T>& v : registered_vars<T>)
			data[v.name] = v.var;

		return data;
	}

	template<typename T>
	static void UpdateRegisteredVars(const json& data)
	{
		for (SettingVar<T>& var : registered_vars<T>)
		{
			if (data.contains(var.name))
				var.var = data.at(var.name);
		}
	}

	void FindAvailableConfigs()
	{
		available_configs.clear();

		for (auto& entry : fs::directory_iterator(Utils::GetExePath()))
			if (entry.path().extension() == config_extension)
				available_configs.emplace_back(entry.path(), entry.last_write_time());
	}

	bool LoadConfig(std::filesystem::path& path)
	{
		if (!fs::exists(path))
			return false;

		json data;

		std::stringstream ss;
		std::ifstream f(path);
		if (!f)
			return false;

		ss << f.rdbuf();

		f.close();

		try
		{
			data = json::parse(ss.str());
		}
		catch (json::parse_error& e)
		{
			MessageBoxA(NULL, e.what(), "Config read error", MB_ICONWARNING | MB_OK);
			return false;
		}

		UpdateRegisteredVars<bool>(data);
		UpdateRegisteredVars<uint32_t>(data);
		UpdateRegisteredVars<int>(data);
		UpdateRegisteredVars<float>(data);
		UpdateRegisteredVars<double>(data);

		UI::Settings::main_col = ImGui::ColorConvertU32ToFloat4(UI::Settings::main_col_u32);

		return true;
	}

	bool SaveConfig(std::filesystem::path& out_path)
	{
		json data;

		data.update(SerializeVars<bool>());
		data.update(SerializeVars<uint32_t>());
		data.update(SerializeVars<int>());
		data.update(SerializeVars<float>());
		data.update(SerializeVars<double>());

		std::ofstream f(out_path);
		if (!f)
			return false;

		f << data.dump() << std::endl;

		f.close();

		return true;
	}

	std::string SaveConfig()
	{
		json data;

		// Serialize each type separately to isolate failures
		auto safe_update = [&](const char* type_name, auto fn) -> std::string {
			try {
				data.update(fn());
				return "";
			} catch (const std::exception& e) {
				return std::string("ERR[") + type_name + "]: " + e.what();
			}
		};

		std::string err;
		err += safe_update("bool", SerializeVars<bool>);
		err += safe_update("u32", SerializeVars<uint32_t>);
		err += safe_update("int", SerializeVars<int>);
		err += safe_update("float", SerializeVars<float>);
		err += safe_update("double", SerializeVars<double>);

		if (!err.empty())
			return err;

		return data.dump();
	}

	void InitKeyConfig()
	{
		key_binds.emplace_back("AimAssist Key", 0,
			[&]
			{
				AimAssist::enabled = !AimAssist::enabled;
			}
		);
	}

	void InitConfigVars()
	{
		// keybinds
		for (KeyAction& ka : key_binds)
			RegisterSetting(ka.name, ka.key);

		RegisterSetting("AimAssist Enabled", AimAssist::enabled);
		RegisterSetting("AimAssist SpeedMin", AimAssist::speed_min);
		RegisterSetting("AimAssist SpeedMax", AimAssist::speed_max);
		RegisterSetting("AimAssist OnClick", AimAssist::on_click);
		RegisterSetting("AimAssist BreakBlocks", AimAssist::break_blocks);
		RegisterSetting("AimAssist WeaponsOnly", AimAssist::weapons_only);
		RegisterSetting("AimAssist SprintOnly", AimAssist::sprint_only);
		RegisterSetting("AimAssist FOV", AimAssist::fov);
		RegisterSetting("AimAssist IgnoreBehindBlocks", AimAssist::ignore_behind_blocks);
		RegisterSetting("AimAssist IgnoreInvisible", AimAssist::ignore_invisible);
		RegisterSetting("AimAssist FirstReactionDelay", AimAssist::first_reaction_delay_ms);
		RegisterSetting("AimAssist SpeedRandomDelta", AimAssist::speed_random_delta);
		RegisterSetting("AimAssist Smoothness", AimAssist::smoothness);
		RegisterSetting("AimAssist MinMultipoint", AimAssist::min_multipoint);
	RegisterSetting("AimAssist MaxMultipoint", AimAssist::max_multipoint);
		RegisterSetting("AimAssist MinFOV", AimAssist::min_fov);
		RegisterSetting("AimAssist MinBlocks", AimAssist::min_blocks);
		RegisterSetting("AimAssist MaxBlocks", AimAssist::max_blocks);
		RegisterSetting("AimAssist LockDuration", AimAssist::lock_duration_ms);
		RegisterSetting("AimAssist Cooldown", AimAssist::cooldown_ms);
		RegisterSetting("AimAssist DeviationYaw", AimAssist::deviation_yaw);
		RegisterSetting("AimAssist DeviationPitch", AimAssist::deviation_pitch);
		RegisterSetting("AimAssist ArtificialElevation", AimAssist::artificial_elevation);

		RegisterSetting("Main Col", UI::Settings::main_col_u32);
	}

	bool SetKey(std::string_view name, int key)
	{
		for (KeyAction& action : key_binds)
		{
			if (strncmp(action.name, name.data(), name.length()) == 0)
			{
				action.key = key;
				return true;
			}
		}

		return false;
	}

	KeyAction* GetKey(std::string_view name)
	{
		for (KeyAction& action : key_binds)
		{
			if (strncmp(action.name, name.data(), name.length()) == 0)
				return &action;
		}
		return nullptr;
	}

}

