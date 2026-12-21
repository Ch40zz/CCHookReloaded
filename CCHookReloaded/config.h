#pragma once

#include <cmath>
#include <cwchar>

struct SConfig
{
	// General
	const char *pakName = "cch";


	// Chams
	bool pickupChams = true;
	vec4_t pickupVisRGBA = { 0, 255, 0, 0 };
	vec4_t pickupInvRGBA = { 0,  40, 0, 0 };

	bool missileChams = true;
	vec4_t missileVisRGBA = { 255, 0, 0, 0 };
	vec4_t missileInvRGBA = {  80, 0, 0, 0 };

	bool playerChams = true;
	bool playerOutlineChams = false;
	bool playerCorpseChams = true;
	vec4_t playerVulnRGBA   = { 255, 0, 0,   0 };
	vec4_t playerInvulnRGBA = { 255, 0, 255, 0 };
	qhandle_t& playerShader = media.coverShader;


	// Visuals
	bool scopedWalk = true;
	bool noScopeFov = false;
	bool noScopeBlackout = true;
	bool bulletTracers = false;
	bool grenadeTrajectory = true;
	bool noDamageFeedback = true;
	bool noCamExplosionShake = true;
	bool noSmoke = true;
	bool noFoliage = true;
	bool noWeather = true;


	// Aimbot
	bool aimbotEnabled = true;
	bool aimbotScreenDist = true;
	int  aimbotAimkey = VK_LBUTTON; // 0 = No Aimkey
	bool aimbotStickyAim = true;
	bool aimbotStickyAutoReset = true;
	bool aimbotLockViewangles = true;
	bool aimbotAutoshoot = false;
	bool aimbotAutocrouch = false;
	bool aimbotVelocityPrediction = false;
	bool aimbotPingPrediction = false;
	bool aimbotHumanAim = false;
	float aimbotHumanFovX = 10.0f;
	float aimbotHumanFovY = 15.0f;
	float aimbotHumanFovMaxX = 5.0f;
	float aimbotHumanFovMaxY = 10.0f;
	float aimbotHumanSpeed = 0.0666f;
	float aimbotHeadBoxTraceStep = 0.5f;
	float aimbotBodyBoxTraceStep = 0.3f;
	float aimbotHeadHeightOffset = 0.0f; // -5.0f aims roughly at the neck


	// Spoofer
	// nullptr:	do not spoof
	// string:	spoof to that value, fill '?' with random hex chars
	const char *etproGuid = "????????????????????????????????????????"; //SHA1 hash, uppercase
	const char *nitmodMac = "04-92-26-??-??-??"; // MAC Address, uppercase, byte separation: '-'
	uint32_t spoofSeed = 0; // 0 = Random each game start


	// Misc
	bool spectatorWarning = true;
	bool enemySpawnTimer = true;
	bool customDmgSounds = true;
	bool quickUnbanReconnect = true; // F10
	bool cleanScreenshots = true;
	bool cvarUnlocker = false; // Might be detected by some Anti-Cheats
	bool picmipHack = false; // Visible on Screenshots
	bool bunnyHop = true;


	// ESP
	bool visibleCheck = false;
	bool headBbox = true;
	bool bodyBbox = false;
	bool boneEsp = true;
	bool nameEsp = false;
	int nameEspMode = 0; // 0 = Anchor Feet, 1 = Anchor Head
	bool missileEsp = true;
	bool missileRadius = false;
	bool pickupEsp = true;
	float maxEspDistance = FLT_MAX;
};

inline SConfig cfg;

inline wchar_t cfgFilePath[MAX_PATH] = {};

inline constexpr DWORD kConfigPathHintMagic = 0x4343494E; // 'CCIN'

struct SConfigPathHint
{
	DWORD magic;
	wchar_t path[MAX_PATH + 1];
};

struct SConfigBoolEntry
{
	const wchar_t* section;
	const wchar_t* key;
	bool* value;
};

struct SConfigFloatEntry
{
	const wchar_t* section;
	const wchar_t* key;
	float* value;
};

inline wchar_t* FindLastSlash(wchar_t* path)
{
	wchar_t* slashBack = wcsrchr(path, L'\\');
	wchar_t* slashFwd = wcsrchr(path, L'/');
	if (!slashBack)
		return slashFwd;
	if (!slashFwd)
		return slashBack;
	return slashBack > slashFwd ? slashBack : slashFwd;
}

inline bool SetIniExtension(wchar_t* path, size_t capacity)
{
	wchar_t* lastSlash = FindLastSlash(path);
	wchar_t* dot = wcsrchr(path, L'.');
	wchar_t* target = (dot && (!lastSlash || dot > lastSlash)) ? dot : (path + wcslen(path));
	const size_t remaining = capacity - static_cast<size_t>(target - path);
	if (remaining < 5)
		return false;

	return wcscpy_s(target, remaining, L".ini") == 0;
}

inline bool TryCopyConfigPathHint(LPVOID lpReserved, wchar_t* dest, size_t capacity)
{
	if (reinterpret_cast<uintptr_t>(lpReserved) <= 0xFFFF)
		return false;

	MEMORY_BASIC_INFORMATION mbi = {};
	if (!VirtualQuery(lpReserved, &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT)
		return false;

	if (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))
		return false;

	const uintptr_t regionEnd = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
	const uintptr_t ptr = reinterpret_cast<uintptr_t>(lpReserved);
	if (ptr > regionEnd || (regionEnd - ptr) < sizeof(SConfigPathHint))
		return false;

	const auto* hint = static_cast<const SConfigPathHint*>(lpReserved);
	if (hint->magic != kConfigPathHintMagic)
		return false;

	const size_t len = wcsnlen(hint->path, MAX_PATH);
	if (len == 0 || len >= capacity)
		return false;

	return wcsncpy_s(dest, capacity, hint->path, len) == 0;
}

inline void InitConfigPath(HMODULE hModule, LPVOID lpReserved = nullptr)
{
	cfgFilePath[0] = L'\0';

	// Primary path: works for LdrLoadDll and standard DLL loaders
	const DWORD modLen = hModule ? GetModuleFileNameW(hModule, cfgFilePath, MAX_PATH) : 0;
	if (modLen > 0 && modLen < MAX_PATH && SetIniExtension(cfgFilePath, MAX_PATH))
		return;

	// Manual-map path: CCInject passes the .ini path in lpReserved
	cfgFilePath[0] = L'\0';
	if (TryCopyConfigPathHint(lpReserved, cfgFilePath, MAX_PATH))
		return;

	// Fallback: place cchook.ini next to the host executable
	cfgFilePath[0] = L'\0';
	const DWORD exeLen = GetModuleFileNameW(nullptr, cfgFilePath, MAX_PATH);
	if (exeLen == 0 || exeLen >= MAX_PATH)
	{
		cfgFilePath[0] = L'\0';
		return;
	}

	wchar_t* lastSlash = FindLastSlash(cfgFilePath);
	if (!lastSlash)
	{
		cfgFilePath[0] = L'\0';
		return;
	}

	constexpr wchar_t kFallbackName[] = L"cchook.ini";
	const size_t remaining = MAX_PATH - static_cast<size_t>((lastSlash + 1) - cfgFilePath);
	if (remaining < std::size(kFallbackName) || wcscpy_s(lastSlash + 1, remaining, kFallbackName) != 0)
		cfgFilePath[0] = L'\0';
}

inline auto GetBoolConfigEntries()
{
	return std::array<SConfigBoolEntry, 41>{{
		// Aimbot
		{ L"Aimbot", L"aimbotEnabled", &cfg.aimbotEnabled },
		{ L"Aimbot", L"aimbotScreenDist", &cfg.aimbotScreenDist },
		{ L"Aimbot", L"aimbotStickyAim", &cfg.aimbotStickyAim },
		{ L"Aimbot", L"aimbotStickyAutoReset", &cfg.aimbotStickyAutoReset },
		{ L"Aimbot", L"aimbotLockViewangles", &cfg.aimbotLockViewangles },
		{ L"Aimbot", L"aimbotAutoshoot", &cfg.aimbotAutoshoot },
		{ L"Aimbot", L"aimbotAutocrouch", &cfg.aimbotAutocrouch },
		{ L"Aimbot", L"aimbotVelocityPrediction", &cfg.aimbotVelocityPrediction },
		{ L"Aimbot", L"aimbotPingPrediction", &cfg.aimbotPingPrediction },
		{ L"Aimbot", L"aimbotHumanAim", &cfg.aimbotHumanAim },
		// Visuals
		{ L"Visuals", L"scopedWalk", &cfg.scopedWalk },
		{ L"Visuals", L"noScopeFov", &cfg.noScopeFov },
		{ L"Visuals", L"noScopeBlackout", &cfg.noScopeBlackout },
		{ L"Visuals", L"bulletTracers", &cfg.bulletTracers },
		{ L"Visuals", L"grenadeTrajectory", &cfg.grenadeTrajectory },
		{ L"Visuals", L"noDamageFeedback", &cfg.noDamageFeedback },
		{ L"Visuals", L"noCamExplosionShake", &cfg.noCamExplosionShake },
		{ L"Visuals", L"noSmoke", &cfg.noSmoke },
		{ L"Visuals", L"noFoliage", &cfg.noFoliage },
		{ L"Visuals", L"noWeather", &cfg.noWeather },
		// Chams
		{ L"Chams", L"pickupChams", &cfg.pickupChams },
		{ L"Chams", L"missileChams", &cfg.missileChams },
		{ L"Chams", L"playerChams", &cfg.playerChams },
		{ L"Chams", L"playerOutlineChams", &cfg.playerOutlineChams },
		{ L"Chams", L"playerCorpseChams", &cfg.playerCorpseChams },
		// ESP
		{ L"ESP", L"visibleCheck", &cfg.visibleCheck },
		{ L"ESP", L"headBbox", &cfg.headBbox },
		{ L"ESP", L"bodyBbox", &cfg.bodyBbox },
		{ L"ESP", L"boneEsp", &cfg.boneEsp },
		{ L"ESP", L"nameEsp", &cfg.nameEsp },
		{ L"ESP", L"missileEsp", &cfg.missileEsp },
		{ L"ESP", L"missileRadius", &cfg.missileRadius },
		{ L"ESP", L"pickupEsp", &cfg.pickupEsp },
		// Misc
		{ L"Misc", L"spectatorWarning", &cfg.spectatorWarning },
		{ L"Misc", L"enemySpawnTimer", &cfg.enemySpawnTimer },
		{ L"Misc", L"customDmgSounds", &cfg.customDmgSounds },
		{ L"Misc", L"quickUnbanReconnect", &cfg.quickUnbanReconnect },
		{ L"Misc", L"cleanScreenshots", &cfg.cleanScreenshots },
		{ L"Misc", L"cvarUnlocker", &cfg.cvarUnlocker },
		{ L"Misc", L"picmipHack", &cfg.picmipHack },
		{ L"Misc", L"bunnyHop", &cfg.bunnyHop },
	}};
}

inline auto GetFloatConfigEntries()
{
	return std::array<SConfigFloatEntry, 8>{{
		{ L"Aimbot", L"aimbotHumanFovX", &cfg.aimbotHumanFovX },
		{ L"Aimbot", L"aimbotHumanFovY", &cfg.aimbotHumanFovY },
		{ L"Aimbot", L"aimbotHumanFovMaxX", &cfg.aimbotHumanFovMaxX },
		{ L"Aimbot", L"aimbotHumanFovMaxY", &cfg.aimbotHumanFovMaxY },
		{ L"Aimbot", L"aimbotHumanSpeed", &cfg.aimbotHumanSpeed },
		{ L"Aimbot", L"aimbotHeadBoxTraceStep", &cfg.aimbotHeadBoxTraceStep },
		{ L"Aimbot", L"aimbotBodyBoxTraceStep", &cfg.aimbotBodyBoxTraceStep },
		{ L"Aimbot", L"aimbotHeadHeightOffset", &cfg.aimbotHeadHeightOffset },
	}};
}

inline bool LoadConfigBool(const wchar_t* section, const wchar_t* key, bool& val)
{
	wchar_t buf[32] = {};
	if (GetPrivateProfileStringW(section, key, L"", buf, static_cast<DWORD>(std::size(buf)), cfgFilePath) == 0)
		return true;

	wchar_t* endPtr = nullptr;
	const long parsed = wcstol(buf, &endPtr, 10);
	if (endPtr == buf || *endPtr != L'\0' || (parsed != 0 && parsed != 1))
		return true;

	val = parsed != 0;
	return false;
}

inline void SaveConfigBool(const wchar_t* section, const wchar_t* key, bool val)
{
	WritePrivateProfileStringW(section, key, val ? L"1" : L"0", cfgFilePath);
}

inline bool LoadConfigFloat(const wchar_t* section, const wchar_t* key, float& val)
{
	wchar_t buf[64] = {};
	if (GetPrivateProfileStringW(section, key, L"", buf, static_cast<DWORD>(std::size(buf)), cfgFilePath) == 0)
		return true;

	wchar_t* endPtr = nullptr;
	const float parsed = wcstof(buf, &endPtr);
	if (endPtr == buf || *endPtr != L'\0' || !std::isfinite(parsed))
		return true;

	val = parsed;
	return false;
}

inline void SaveConfigFloat(const wchar_t* section, const wchar_t* key, float val)
{
	wchar_t buf[32] = {};
	_snwprintf_s(buf, sizeof(buf) / sizeof(buf[0]), L"%.6f", val);
	WritePrivateProfileStringW(section, key, buf, cfgFilePath);
}

inline void SaveConfig()
{
	if (!cfgFilePath[0])
		return;

	for (const auto& entry : GetBoolConfigEntries())
		SaveConfigBool(entry.section, entry.key, *entry.value);

	for (const auto& entry : GetFloatConfigEntries())
		SaveConfigFloat(entry.section, entry.key, *entry.value);

	WritePrivateProfileStringW(nullptr, nullptr, nullptr, cfgFilePath);
}

inline void LoadConfig()
{
	if (!cfgFilePath[0])
		return;

	bool needsSave = (GetFileAttributesW(cfgFilePath) == INVALID_FILE_ATTRIBUTES);

	for (const auto& entry : GetBoolConfigEntries())
		needsSave |= LoadConfigBool(entry.section, entry.key, *entry.value);

	for (const auto& entry : GetFloatConfigEntries())
		needsSave |= LoadConfigFloat(entry.section, entry.key, *entry.value);

	if (needsSave)
		SaveConfig();
}
