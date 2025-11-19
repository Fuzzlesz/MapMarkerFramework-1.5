#include "DiscoveryMusicManager.h"
#include "ImportManager.h"
#include "LocalMapManager.h"
#include "MMF/MapMarkerInterface.h"
#include "MapConfigLoader.h"
#include "Settings.h"
#include "VendorManager.h"

void MessageHandler(SKSE::MessagingInterface::Message* a_msg)
{
	if (!a_msg) {
		return;
	}

	switch (a_msg->type) {
	case SKSE::MessagingInterface::kPostLoad:
		if (SKSE::GetMessagingInterface()->RegisterListener("InfinityUI", ImportManager::GetMovieDefFromInfinityUI)) {
			logger::info("Successfully registered for InfinityUI messages"sv);
		}
		break;

	case SKSE::MessagingInterface::kDataLoaded:
		Settings::GetSingleton()->LoadSettings();
		MapConfigLoader::GetSingleton()->LoadAll();
		VendorManager::GetSingleton()->Load();
		MMF::Impl::MapMarkerInterface::Dispatch();
		break;
	}
}

void InitializeLog()
{
	auto path = logger::log_directory();
	if (!path) {
		util::report_and_fail("Failed to find standard logging directory"sv);
	}

	*path /= fmt::format(FMT_STRING("{}.log"), Version::PROJECT);
	auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true);

	auto log = std::make_shared<spdlog::logger>("global log"s, std::move(sink));
	log->set_level(spdlog::level::info);
	log->flush_on(spdlog::level::info);

	spdlog::set_default_logger(std::move(log));
	spdlog::set_pattern("[%H:%M:%S] %v"s);

	logger::info(FMT_STRING("{} v{}"), Version::PROJECT, Version::NAME);
}

#ifdef SKYRIM_AE
extern "C" DLLEXPORT constinit auto SKSEPlugin_Version = []() {
	SKSE::PluginVersionData v;
	v.PluginVersion(Version::MAJOR);
	v.PluginName("MapMarkerFramework");
	v.AuthorName("Parapets");
	v.UsesAddressLibrary();
	v.UsesNoStructs();
	v.CompatibleVersions({ SKSE::RUNTIME_LATEST });
	return v;
}();
#else
extern "C" DLLEXPORT bool SKSEAPI SKSEPlugin_Query(const SKSE::QueryInterface* a_skse, SKSE::PluginInfo* a_info)
{
	a_info->infoVersion = SKSE::PluginInfo::kVersion;
	a_info->name = "MapMarkerFramework";
	a_info->version = Version::MAJOR;

	if (a_skse->IsEditor()) {
		logger::critical("Loaded in editor, marking as incompatible"sv);
		return false;
	}

	const auto ver = a_skse->RuntimeVersion();
	if (ver < SKSE::RUNTIME_SSE_1_5_39) {
		logger::critical(FMT_STRING("Unsupported runtime version {}"), ver.string());
		return false;
	}

	return true;
}
#endif

extern "C" DLLEXPORT bool SKSEAPI SKSEPlugin_Load(const SKSE::LoadInterface* a_skse)
{
	InitializeLog();
	logger::info("Game version : {}", a_skse->RuntimeVersion().string());

	SKSE::Init(a_skse);

	SKSE::AllocTrampoline(42);

	DiscoveryMusicManager::InstallHooks();
	ImportManager::InstallHooks();
	LocalMapManager::InstallHooks();

	const auto messaging = SKSE::GetMessagingInterface();
	if (!messaging->RegisterListener(MessageHandler)) {
		return false;
	}

	return true;
}
