#include "pch.h"
#include "main.h"

#include "spdlog/sinks/basic_file_sink.h"
#include "ipc.h"

#include "jvm.h"

#include "utils.h"
#include "windump.h"

#include "aim_assist.h"
#include "vars_updater.h"

#include "nlohmann/json.hpp"

#include "hooks/wglswapbuffers.h"
#include "hooks/get_raw_input_data.h"
#include "hooks/hooks.h"

DWORD WINAPI Init()
{
	logger = std::make_unique<Logger>();

	// Create a crash dump file 
	SetUnhandledExceptionFilter(Utils::UnhandledExceptionHandler);

	STRIKE_LOG("Setup IPC");
	// Setup IPC 
	Utils::IPC ipc;

	if (!ipc.OpenMappedFile("DLLMappingObj"))
	{
		STRIKE_ERROR("Failed to init IPC");
		CleanUp();
		return 1;
	}

	STRIKE_LOG("JVM");

	// get jvm 
	HMODULE jvm_handle = GetModuleHandleA("jvm.dll");
	if (!jvm_handle)
	{
		STRIKE_ERROR("Failed to get jvm handle");
		CleanUp();
		return 1;
	}

	STRIKE_LOG("JVM handle: {}", (void*)jvm_handle);

	JVM::oJNI_GetCreatedJavaVMs = reinterpret_cast<JVM::hJNI_GetCreatedJavaVMs>(GetProcAddress(jvm_handle, "JNI_GetCreatedJavaVMs"));
	JVM::oJVM_GetMethodIxNameUTF = reinterpret_cast<JVM::hJVM_GetMethodIxNameUTF>(GetProcAddress(jvm_handle, "JVM_GetMethodIxNameUTF"));
	JVM::oJVM_GetMethodIxSignatureUTF = reinterpret_cast<JVM::hJVM_GetMethodIxSignatureUTF>(GetProcAddress(jvm_handle, "JVM_GetMethodIxSignatureUTF"));
	JVM::oJVM_GetClassMethodsCount = reinterpret_cast<JVM::hJVM_GetClassMethodsCount>(GetProcAddress(jvm_handle, "JVM_GetClassMethodsCount"));

	if (!JVM::oJNI_GetCreatedJavaVMs)
	{
		STRIKE_ERROR("Failed to get JNI_GetCreatedJavaVMs");
		CleanUp();
		return 1;
	}

	JVM::oJNI_GetCreatedJavaVMs(&jvm, 1, nullptr);

	if (!jvm)
	{
		STRIKE_ERROR("JVM is nullptr: {}", (void*)jvm);
		CleanUp();
		return 1;
	}

	if (jvm->AttachCurrentThread((void**)(&env_main), nullptr) != JNI_OK)
	{
		STRIKE_ERROR("Failed to call AttachCurrentThread");
		CleanUp();
		return 1;
	}

	if (!env_main)
	{
		STRIKE_ERROR("Main jni env is nullptr");
		CleanUp();
		return 1;
	}

	// jvmti 
	if (jvm->GetEnv((void**)&jvmti_env, JVMTI_VERSION_1) != JNI_OK)
	{
		STRIKE_LOG("Can't get JVMTI");
		CleanUp();
		return 1;
	}

	STRIKE_LOG("Hooks");
	// Hooks
	Hooks::SetWGLSwapBuffersHook();
	Hooks::HookRawInputData();
	MH_EnableHook(MH_ALL_HOOKS);
	
	is_running = true;

	STRIKE_LOG("Launching module threads");

	std::array<std::pair<std::string, std::thread>, 2> module_threads{};
	const auto module_thread = [&](std::function<void(JNIEnv*)> module_update)
		{
			JNIEnv* env = nullptr;

			jvm->GetEnv(reinterpret_cast<void**>(&env), env_main->GetVersion());
			jvm->AttachCurrentThread(reinterpret_cast<void**>(&env), nullptr);
			while (is_running)
				module_update(env);

			STRIKE_LOG("Closing a thread");
			jvm->DetachCurrentThread();
		};

	//module_threads[0] = {"PotUpdate", std::thread(module_thread, vars_updater::UpdatePotions) };
	//module_threads[1] = {"PotCounter", std::thread(module_thread, PotCounter::Update) };

	std::thread updater_thread(UpdateSettings, std::ref(ipc));

	AimAssist::Init();

	STRIKE_LOG("Starting main update loop");

	// Wait for GUI window to be ready
	int window_retries = 0;
	int update_count = 0;
	bool logged_first_update = false;
	while (is_running)
	{
		if (!FindWindowA(NULL, "Aim Research"))
		{
			window_retries++;
			if (window_retries > 20)
			{
				STRIKE_LOG("Window not found after retries, closing");
				is_running = false;
				break;
			}
			Sleep(100);
			continue;
		}
		window_retries = 0;

		vars_updater::Update(env_main);

		// Log the first successful update to confirm JNI is working
		if (!logged_first_update)
		{
			const auto& lp = vars_updater::GetLocalPlayer();
			const auto& players = vars_updater::GetPlayers();
			STRIKE_LOG("[Update] First update - LocalPlayer pos: {:.1f}, {:.1f}, {:.1f} yaw: {:.1f} pitch: {:.1f}",
				lp.position.x, lp.position.y, lp.position.z, lp.yaw, lp.pitch);
			STRIKE_LOG("[Update] Players found: {} | is_swinging: {} | sprinting: {} | held_item: {}",
				players.size(), lp.is_swinging, lp.sprinting, lp.held_item);
			STRIKE_LOG("[Update] AimAssist enabled: {} | on_click: {} | fov: {} | speed_min: {:.1f} speed_max: {:.1f}",
				AimAssist::enabled, AimAssist::on_click, AimAssist::fov, AimAssist::speed_min, AimAssist::speed_max);
			if (lp.position.x == 0.0 && lp.position.y == 0.0 && lp.position.z == 0.0)
				STRIKE_ERROR("[Update] WARNING: Player position is 0,0,0 - JNI field lookups may be failing!");
			logged_first_update = true;
		}

		// Log periodically (every ~5 seconds at 1ms sleep = ~5000 iterations)
		update_count++;
		if (update_count % 5000 == 0)
		{
			const auto& lp = vars_updater::GetLocalPlayer();
			const auto& players = vars_updater::GetPlayers();
			STRIKE_LOG("[Tick] pos: {:.1f},{:.1f},{:.1f} players: {} swing: {} enabled: {} pending_dx: {} pending_dy: {}",
				lp.position.x, lp.position.y, lp.position.z, players.size(),
				lp.is_swinging, AimAssist::enabled,
				AimAssist::pending_dx.load(), AimAssist::pending_dy.load());
		}

		AimAssist::Update(env_main);
		Sleep(1);
	}

	STRIKE_LOG("Is running stopped");

	AimAssist::Close();

	updater_thread.join();

	// Hooks
	Hooks::WGLSwapBuffersDispose();
	MH_DisableHook(MH_ALL_HOOKS);
	MH_Uninitialize();

	//for (auto& [name, thread] : module_threads)
	//{
	//	STRIKE_LOG("Joining thread module {}", name);
	//	thread.join();
	//}

	CleanUp();
	return 0;
}

void UpdateSettings(Utils::IPC& ipc)
{
	using json = nlohmann::json;

	// Map once and keep the view alive — the shared physical pages are
	// coherent, so GUI writes are immediately visible through this view.
	void* mapped_data = ipc.MapData();
	if (!mapped_data)
	{
		STRIKE_ERROR("UpdateSettings: Failed to map IPC data");
		return;
	}


	while (is_running)
	{
		try
		{
			std::string mapped_data_str = (char*)mapped_data;
			size_t end_pos = mapped_data_str.find("END");
			if (end_pos == std::string::npos)
			{
				Sleep(100);
				continue;
			}

			mapped_data_str = mapped_data_str.substr(0, end_pos);

			if (mapped_data_str.empty())
			{
				Sleep(100);
				continue;
			}

			json data = json::parse(mapped_data_str);

			// Use value() with defaults so a missing key doesn't block all other settings
			AimAssist::enabled = data.value("AimAssist Enabled", AimAssist::enabled);
			AimAssist::speed_min = data.value("AimAssist SpeedMin", AimAssist::speed_min);
			AimAssist::speed_max = data.value("AimAssist SpeedMax", AimAssist::speed_max);
			AimAssist::on_click = data.value("AimAssist OnClick", AimAssist::on_click);
			AimAssist::break_blocks = data.value("AimAssist BreakBlocks", AimAssist::break_blocks);
			AimAssist::weapons_only = data.value("AimAssist WeaponsOnly", AimAssist::weapons_only);
			AimAssist::sprint_only = data.value("AimAssist SprintOnly", AimAssist::sprint_only);
			AimAssist::fov = data.value("AimAssist FOV", (int)AimAssist::fov);
			AimAssist::ignore_behind_blocks = data.value("AimAssist IgnoreBehindBlocks", AimAssist::ignore_behind_blocks);
			AimAssist::ignore_invisible = data.value("AimAssist IgnoreInvisible", AimAssist::ignore_invisible);
			AimAssist::first_reaction_delay_ms = data.value("AimAssist FirstReactionDelay", (int)AimAssist::first_reaction_delay_ms);
			AimAssist::speed_random_delta = data.value("AimAssist SpeedRandomDelta", AimAssist::speed_random_delta);
			AimAssist::smoothness = data.value("AimAssist Smoothness", AimAssist::smoothness);
			AimAssist::min_multipoint = data.value("AimAssist MinMultipoint", (int)AimAssist::min_multipoint);
			AimAssist::max_multipoint = data.value("AimAssist MaxMultipoint", (int)AimAssist::max_multipoint);
			AimAssist::min_fov = data.value("AimAssist MinFOV", (int)AimAssist::min_fov);
			AimAssist::min_blocks = data.value("AimAssist MinBlocks", (int)AimAssist::min_blocks);
			AimAssist::max_blocks = data.value("AimAssist MaxBlocks", (int)AimAssist::max_blocks);
			AimAssist::lock_duration_ms = data.value("AimAssist LockDuration", AimAssist::lock_duration_ms);
			AimAssist::cooldown_ms = data.value("AimAssist Cooldown", AimAssist::cooldown_ms);
			AimAssist::deviation_yaw = data.value("AimAssist DeviationYaw", AimAssist::deviation_yaw);
			AimAssist::deviation_pitch = data.value("AimAssist DeviationPitch", AimAssist::deviation_pitch);
			AimAssist::artificial_elevation = data.value("AimAssist ArtificialElevation", AimAssist::artificial_elevation);
		}
		catch (...) {}

		Sleep(100);
	}

	ipc.UnMapData();
}

void CleanUp()
{
	static bool cleaned_up = false;

	if (cleaned_up)
		return; 

	is_running = false;

	if (jvm)
		jvm->DetachCurrentThread();

	FreeLibraryAndExitThread(module_handle, 0);

	cleaned_up = true;
}
