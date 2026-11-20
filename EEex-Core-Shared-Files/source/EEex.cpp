
#include <algorithm>
#include <chrono>
#include <climits>
#include <optional>
#include <sstream>
#include <unordered_set>

#include <mbstring.h>

#include "Baldur_generated.h"
#include "EEex.h"
#include "engine_function_names.hpp"
#include "infinity_loader_util_api.h"
#include "lua_util.hpp"
#include "menu_util.hpp"
#include "profiler.hpp"
#include "script_folder.hpp"
#include "time_util.hpp"
#include "uncap_fps.hpp"
#include "util.hpp"

//---------------------------//
//          Defines          //
//---------------------------//

/////////////////////////////
// Hook Integrity Watchdog //
/////////////////////////////

constexpr uintptr_t HOOK_INTEGRITY_WATCHDOG_STACK_SNAPSHOT_SIZE = 256;

//////////////////
// Stutter Util //
//////////////////

#define STUTTER_LOGGING

#ifdef STUTTER_LOGGING
	#define STUTTER_LOG_START(retType, stutterLogName) return logStutter<retType>(stutterLogName, [&]() -> retType {
	#define STUTTER_LOG_END });
#else
	#define STUTTER_LOG_START(retType, stutterLogName)
	#define STUTTER_LOG_END
#endif

///////////
// Stats //
///////////

// Needs to be updated if Beamdog ever adds a new stat
#define FIRST_EXTENDED_STAT_ID 203

////////////////
// Projectile //
////////////////

//#define PROJECTILE_MUTATORS_DISABLED

/////////////////////////////
// Hook Integrity Watchdog //
/////////////////////////////

struct HookIntegrityWatchdogSnapshotData {
	RegisterValues registers;
	byte stack[HOOK_INTEGRITY_WATCHDOG_STACK_SNAPSHOT_SIZE];
};

struct HookIntegrityWatchdogIgnoreInstance {
	EEex_HookIntegrityWatchdogRegister registers;
	std::vector<std::pair<uintptr_t, uintptr_t>> stackRanges;
};

struct HookIntegrityWatchdogIgnoreData {
	std::unordered_map<size_t, HookIntegrityWatchdogIgnoreInstance> instances;
};

thread_local std::vector<HookIntegrityWatchdogSnapshotData> hookIntegrityWatchdogSnapshotVector;
std::unordered_map<uintptr_t, HookIntegrityWatchdogIgnoreData> hookIntegrityWatchdogIgnoreMap;

thread_local uintptr_t hookIntegrityWatchdogCachedStackBase = getStackBase();

///////////////
// Actionbar //
///////////////

bool actionbarIgnoreEngineStartup = true;

//////////////////
// Stutter Util //
//////////////////

bool topLevel = true;

///////////
// Stats //
///////////

struct EnabledActionListenerData {
	char funcName[9];
	CGameEffect* pEffect;
};

struct ButtonTypeOverride {
	int buttonType;
	int overrideType;
};

struct ButtonIndexOverride {
	int buttonIndex;
	int overrideType;
	int targetConfig;
};

struct ExStatData {
	std::unordered_set<uint> exSpellStates{};
	std::unordered_map<int, int> exStatValues{};
	// op280
	int forcedWildSurgeNumber = 0;
	bool suppressWildSurgeVisuals = false;
	// op403
	std::vector<CGameEffect*> screenEffects;
	// op404
	std::vector<ButtonTypeOverride> buttonTypeOverrides;
	// op405
	std::vector<ButtonIndexOverride> buttonIndexOverrides;
	// op408
	std::vector<CGameEffect*> projectileMutatorEffects;
	// op409
	std::vector<EnabledActionListenerData> enableActionListenerEffects;
};

std::unordered_map<void*, ExStatData> exStatDataMap{};

struct ExStatInfo {
	int min;
	int max;
	int def;
};

std::unordered_map<int, ExStatInfo> exStatInfoMap{};

struct ExScriptData {
	bool bPlayerScript;
};

std::unordered_map<void*, ExScriptData> exScriptDataMap{};

////////////
// Opcode //
////////////

struct ExEffectInfo {
	bool bypassOp120;
};

std::unordered_map<void*, ExEffectInfo> exEffectInfoMap{};

////////////////
// Projectile //
////////////////

std::unordered_map<uintptr_t, std::pair<const char*, EEex::ProjectileType>> projVFTableToType{};

////////////
// Sprite //
////////////

struct ExSpriteData {

	EngineVal<CVidBitmap> combatRoundsOverride[5]{};
	Array<int, 3> oldDisabledSpellTypes;
	bool deferredAfterListsResolvedPending = false;
	int oldDisableSpells = 0;
	uint64_t uuid = 0;
	// op25 / op78 / op98 / op272 (param2 BIT16) - m_worldTime.m_gameTime of this sprite's last regenerated persistent
	//                                             effect update; empty until the first one
	std::optional<uint> lastPersistantEffectsUpdateTick{};
	// op232 (param2 BIT16) - m_worldTime.m_gameTime of this sprite's last neutral contingency pass (empty until the
	//                        first one), and the interval, in game ticks, between two passes
	std::optional<uint> lastNeutralContingencyPassTick{};
	uint neutralContingencyPassInterval = 0;

	ExSpriteData() {
		std::fill_n(oldDisabledSpellTypes.data, 3, 0);
	}
};

struct ExUUIDData {
	CGameSprite* pSprite;
};

std::unordered_map<void*, ExSpriteData> exSpriteDataMap{};
std::unordered_map<uint64_t, ExUUIDData> exUUIDDataMap{};

////////////////
// Game State //
////////////////

uint64_t nextUUID = 0;

/////////
// Fix //
/////////

bool exNeedRenderRepass = false;

struct ExUIItemData {
	std::optional<bool> bCollapseScrollbarPadWhenHidden{};
	bool bScrollbarVisible = false;
	int nExtraScrollbarPad = 0;
};

std::unordered_map<StringA, bool> exForceScrollbarRenderForItemName{};
std::unordered_map<void*, ExUIItemData> exUIItemData{};

bool exInUseCaptureItemDeleted = false;
uiItem* exInUseCaptureItem = nullptr;

/////////////
// Exports //
/////////////

std::vector<std::function<void(CGameAIBase*, unsigned char)>> scriptLevelHitCallbacks;
std::vector<std::function<void(int16_t)>> conditionResponseHitCallbacks{};
std::vector<std::function<void(int32_t)>> triggerHitCallbacks{};
std::vector<std::function<void(bool)>> triggerEvaluatedCallbacks{};

//////////
// Menu //
//////////

std::unordered_set<std::string> exTemplateNames{};

//----------------------------------------//
//          Forward Declarations          //
//----------------------------------------//

static bool checkBlockWeaponHit(CGameSprite* pAttackingSprite, CGameSprite* pTargetSprite, CItem* pWeapon, Item_ability_st* pWeaponAbility);

//--------------------------------//
//          Globals Util          //
//--------------------------------//

template<typename T>
void removeCachedEffect(CDerivedStats& stats, std::vector<T> ExStatData::*const vectorPtr, std::function<bool(const T&)> compare) {

	std::vector<T>& vector = exStatDataMap[&stats].*vectorPtr;
	const auto end = vector.end();
	const auto pos = std::find_if(vector.begin(), end, compare);

	if (pos != end) {
		vector.erase(pos);
	}
}

void removeCachedEffect(CDerivedStats& stats, std::vector<CGameEffect*> ExStatData::*const vectorPtr, const CGameEffect *const pEffect) {
	const auto compare = [&](const CGameEffect *const &data) -> bool { return data == pEffect; };
	removeCachedEffect<CGameEffect*>(stats, vectorPtr, compare);
}

//-----------------------------//
//          Math Util          //
//-----------------------------//

template<typename NumType>
NumType clamp(NumType num, NumType minVal, NumType maxVal) {
	return max(minVal, min(num, maxVal));
}

template<typename ClampType, typename NumType>
ClampType clampToType(NumType num) {
	constexpr NumType minVal = (std::numeric_limits<ClampType>::min)();
	constexpr NumType maxVal = (std::numeric_limits<ClampType>::max)();
	return static_cast<ClampType>(clamp(num, minVal, maxVal));
}

template<typename HolderType, typename NumType>
constexpr bool canTypeHoldSum() {
	constexpr HolderType holderMin = (std::numeric_limits<HolderType>::min)();
	constexpr NumType numMin = (std::numeric_limits<NumType>::min)();
	return holderMin / 2 <= numMin;
}

template<typename HolderType, typename NumType>
constexpr bool canTypeHoldProduct() {
	constexpr HolderType holderMin = (std::numeric_limits<HolderType>::min)();
	constexpr NumType numMin = (std::numeric_limits<NumType>::min)();
	return -(holderMin / numMin) <= numMin;
}

template<typename NumType>
NumType clampedSum(NumType num1, NumType num2) {
	static_assert(canTypeHoldSum<__int64, NumType>());
	return clampToType<NumType>(static_cast<__int64>(num1) + num2);
}

template<typename NumType>
NumType clampedPercent(NumType num, NumType percent) {
	static_assert(canTypeHoldProduct<__int64, NumType>());
	return clampToType<NumType>(static_cast<__int64>(num) * percent / 100);
}

//-------------------------------------------//
//          Hook Integrity Watchdog          //
//-------------------------------------------//

__forceinline int operator&(const EEex_HookIntegrityWatchdogRegister a, const EEex_HookIntegrityWatchdogRegister b) {
	return static_cast<__int32>(a) & static_cast<__int32>(b);
}

void EEex::HookIntegrityWatchdogIgnoreStackRange(const uintptr_t address, const size_t instance, const int lowerBound, const int upperBound) {
	hookIntegrityWatchdogIgnoreMap[address].instances[instance].stackRanges.emplace_back(lowerBound, upperBound);
}

void EEex::HookIntegrityWatchdogIgnoreRegisters(const uintptr_t address, const size_t instance, const EEex_HookIntegrityWatchdogRegister registers) {
	hookIntegrityWatchdogIgnoreMap[address].instances[instance].registers = registers;
}

void EEex::HookIntegrityWatchdogEnter(const uintptr_t hookAddress, const RegisterValues *const registers) {

	HookIntegrityWatchdogSnapshotData& hookIntegrityWatchdogSnapshot = hookIntegrityWatchdogSnapshotVector.emplace_back();
	hookIntegrityWatchdogSnapshot.registers = *registers;

	byte *const hookIntegrityWatchdogStackSnapshot = hookIntegrityWatchdogSnapshot.stack;
	const byte *const stackPtr = reinterpret_cast<byte*>(registers->rsp);

	const uintptr_t limit = (std::min)(HOOK_INTEGRITY_WATCHDOG_STACK_SNAPSHOT_SIZE,
		hookIntegrityWatchdogCachedStackBase - reinterpret_cast<uintptr_t>(stackPtr));

	for (uintptr_t i = 0; i < limit; ++i) {
		hookIntegrityWatchdogStackSnapshot[i] = stackPtr[i];
	}
}

void EEex::HookIntegrityWatchdogExit(const uintptr_t hookAddress, const size_t instance, const RegisterValues *const registers) {

	const HookIntegrityWatchdogSnapshotData& hookIntegrityWatchdogSnapshot = hookIntegrityWatchdogSnapshotVector.back();

	const HookIntegrityWatchdogIgnoreInstance* hookIntegrityWatchdogIgnoreInstance = nullptr;
	if (auto itr = hookIntegrityWatchdogIgnoreMap.find(hookAddress); itr != hookIntegrityWatchdogIgnoreMap.end()) {
		auto& hookIntegrityWatchdogIgnoreInstances = itr->second.instances;
		if (auto itr2 = hookIntegrityWatchdogIgnoreInstances.find(instance); itr2 != hookIntegrityWatchdogIgnoreInstances.end()) {
			hookIntegrityWatchdogIgnoreInstance = &itr2->second;
		}
	}

	#define checkRegister(reg, regStr, ignoreFlag) \
		if (hookIntegrityWatchdogSnapshot.registers.reg != registers->reg \
			&& (hookIntegrityWatchdogIgnoreInstance == nullptr || (hookIntegrityWatchdogIgnoreInstance->registers & ignoreFlag) == 0)) \
		{ \
			FPrint("[!][EEex.dll] EEex::HookIntegrityWatchdogExit() - [%p] (instance %llu) %s changed from 0x%X to 0x%X\n", \
				hookAddress, instance, regStr, hookIntegrityWatchdogSnapshot.registers.reg, registers->reg); \
		}

	checkRegister(rax, "rax", EEex_HookIntegrityWatchdogRegister::RAX)
	checkRegister(rbx, "rbx", EEex_HookIntegrityWatchdogRegister::RBX)
	checkRegister(rcx, "rcx", EEex_HookIntegrityWatchdogRegister::RCX)
	checkRegister(rdx, "rdx", EEex_HookIntegrityWatchdogRegister::RDX)
	checkRegister(rbp, "rbp", EEex_HookIntegrityWatchdogRegister::RBP)
	checkRegister(rsp, "rsp", EEex_HookIntegrityWatchdogRegister::RSP)
	checkRegister(rsi, "rsi", EEex_HookIntegrityWatchdogRegister::RSI)
	checkRegister(rdi, "rdi", EEex_HookIntegrityWatchdogRegister::RDI)
	checkRegister(r8,  "r8",  EEex_HookIntegrityWatchdogRegister::R8)
	checkRegister(r9,  "r9",  EEex_HookIntegrityWatchdogRegister::R9)
	checkRegister(r10, "r10", EEex_HookIntegrityWatchdogRegister::R10)
	checkRegister(r11, "r11", EEex_HookIntegrityWatchdogRegister::R11)
	checkRegister(r12, "r12", EEex_HookIntegrityWatchdogRegister::R12)
	checkRegister(r13, "r13", EEex_HookIntegrityWatchdogRegister::R13)
	checkRegister(r14, "r14", EEex_HookIntegrityWatchdogRegister::R14)
	checkRegister(r15, "r15", EEex_HookIntegrityWatchdogRegister::R15)

	const byte *const hookIntegrityWatchdogStackSnapshot = hookIntegrityWatchdogSnapshot.stack;
	const byte *const stackPtr = reinterpret_cast<byte*>(registers->rsp);

	const uintptr_t limit = (std::min)(HOOK_INTEGRITY_WATCHDOG_STACK_SNAPSHOT_SIZE,
		hookIntegrityWatchdogCachedStackBase - reinterpret_cast<uintptr_t>(stackPtr));

	for (uintptr_t i = 0; i < limit; ++i) {

		const byte hookIntegrityWatchdogStackSnapshotByte = hookIntegrityWatchdogStackSnapshot[i];
		const byte stackByte = stackPtr[i];

		if (hookIntegrityWatchdogStackSnapshotByte == stackByte) {
			continue;
		}

		bool ignore = false;

		if (hookIntegrityWatchdogIgnoreInstance != nullptr) {
			for (auto& ignoredRange : hookIntegrityWatchdogIgnoreInstance->stackRanges) {
				if (i >= ignoredRange.first && i <= ignoredRange.second) {
					ignore = true;
					break;
				}
			}
		}

		if (!ignore) {
			FPrint("[!][EEex.dll] EEex::HookIntegrityWatchdogExit() - [%p] (instance %llu) Stack[+0x%X] Changed from 0x%X to 0x%X\n",
				hookAddress, instance, i, hookIntegrityWatchdogStackSnapshotByte, stackByte);
		}
	}

	hookIntegrityWatchdogSnapshotVector.pop_back();
}

uint64_t CGameSprite::GetUUID() {
	if (auto itr = exSpriteDataMap.find(this); itr != exSpriteDataMap.end()) {
		return itr->second.uuid;
	}
	return 0;
}

CGameSprite* EEex::GetSpriteFromUUID(uint64_t uuid) {
	if (auto itr = exUUIDDataMap.find(uuid); itr != exUUIDDataMap.end()) {
		return itr->second.pSprite;
	}
	return nullptr;
}

bool EEex::IsMarshallingCopy() {
	return EEex::bStripUUID;
}

//--------------------------------//
//          Stutter Util          //
//--------------------------------//

void exitStutterLog(const char *const name, TimeType timeTaken) {

	lua_State *const L = *p_g_lua;
	lua_getglobal(L, "EEex_StutterDetector_Private_Times");                       // 1 [ ..., EEex_StutterDetector_Private_Times ]

	lua_pushstring(L, name);                                                      // 2 [ ..., EEex_StutterDetector_Private_Times, name ]
	lua_rawget(L, -2);                                                            // 2 [ ..., EEex_StutterDetector_Private_Times, EEex_StutterDetector_Private_Times[name] -> timeEntry ]

	if (!lua_isnil(L, -1)) {

		lua_rawgeti(L, -1, 1);                                                    // 3 [ ..., EEex_StutterDetector_Private_Times, timeEntry, timeEntry[1] -> count ]
		const lua_Integer count = lua_tointeger(L, -1);
		lua_pop(L, 1);                                                            // 2 [ ..., EEex_StutterDetector_Private_Times, timeEntry ]
		lua_pushinteger(L, count + 1);                                            // 3 [ ..., EEex_StutterDetector_Private_Times, timeEntry, newCount ]
		lua_rawseti(L, -2, 1);                                                    // 2 [ ..., EEex_StutterDetector_Private_Times, timeEntry ]

		lua_rawgeti(L, -1, 2);                                                    // 3 [ ..., EEex_StutterDetector_Private_Times, timeEntry, timeEntry[1] -> totalTimeTaken ]
		const lua_Integer totalTimeTaken = lua_tointeger(L, -1);
		lua_pop(L, 1);                                                            // 2 [ ..., EEex_StutterDetector_Private_Times, timeEntry ]
		lua_pushinteger(L, static_cast<lua_Integer>(totalTimeTaken + timeTaken)); // 3 [ ..., EEex_StutterDetector_Private_Times, timeEntry, newTotalTimeTaken ]
		lua_rawseti(L, -2, 2);                                                    // 2 [ ..., EEex_StutterDetector_Private_Times, timeEntry ]

		lua_pop(L, 2);                                                            // 0 [ ... ]
	}
	else {

		lua_pop(L, 1);                                                            // 1 [ ..., EEex_StutterDetector_Private_Times ]
		lua_pushstring(L, name);                                                  // 2 [ ..., EEex_StutterDetector_Private_Times, name ]
		lua_newtable(L);                                                          // 3 [ ..., EEex_StutterDetector_Private_Times, name, {} -> timeEntry ]

		lua_pushinteger(L, 1);                                                    // 4 [ ..., EEex_StutterDetector_Private_Times, name, timeEntry, 1 ]
		lua_rawseti(L, -2, 1);                                                    // 3 [ ..., EEex_StutterDetector_Private_Times, name, timeEntry ]

		lua_pushinteger(L, static_cast<lua_Integer>(timeTaken));                  // 4 [ ..., EEex_StutterDetector_Private_Times, name, timeEntry, timeTaken ]
		lua_rawseti(L, -2, 2);                                                    // 3 [ ..., EEex_StutterDetector_Private_Times, name, timeEntry ]

		lua_rawset(L, -3);                                                        // 1 [ ..., EEex_StutterDetector_Private_Times ]

		lua_pop(L, 1);                                                            // 0 [ ... ]
	}

	if (topLevel) {

		lua_getglobal(L, "EEex_StutterDetector_Private_TopLevelTime");            // 1 [ ..., EEex_StutterDetector_Private_TopLevelTime ]
		const lua_Integer topLevelTime = lua_tointeger(L, -1);
		lua_pop(L, 1);                                                            // 0 [ ... ]
		lua_pushinteger(L, static_cast<lua_Integer>(topLevelTime + timeTaken));   // 1 [ ..., newTopLevelTime ]
		lua_setglobal(L, "EEex_StutterDetector_Private_TopLevelTime");            // 0 [ ... ]
	}
}

template<typename RetType>
RetType logStutter(const char* name, std::function<RetType()> func) {

	if (!EEex::StutterDetector_Enabled) {
		return func();
	}

	bool oldTopLevel = topLevel;
	topLevel = false;
	TimeType startTime = getTime();
	RetType ret = func();
	TimeType timeTaken = getTime() - startTime;
	topLevel = oldTopLevel;
	exitStutterLog(name, timeTaken);
	return ret;
}

template<>
void logStutter<void>(const char* name, std::function<void()> func) {

	if (!EEex::StutterDetector_Enabled) {
		func();
		return;
	}

	bool oldTopLevel = topLevel;
	topLevel = false;
	TimeType startTime = getTime();
	func();
	TimeType timeTaken = getTime() - startTime;
	topLevel = oldTopLevel;
	exitStutterLog(name, timeTaken);
}

//----------------------------//
//          Lua Util          //
//----------------------------//

// Expects: 0 [ ... ]
// Returns: 1 [ ..., result ]
static void pushGlobalIndexedByInt(lua_State *const L, const char *const globalName, const lua_Integer key) {
	lua_getglobal(L, globalName); // 1 [ ..., global ]
	lua_pushinteger(L, key);      // 2 [ ..., global, key ]
	lua_rawget(L, -2);            // 2 [ ..., global, global[key] -> result ]
	lua_remove(L, -2);            // 1 [ ..., result ]
}

// Contract: Value index must be absolute
// Expects:  1 [ ..., t ]
// Returns:  1 [ ..., t ]
static void setImmediateTableValue(lua_State *const L, const char *const fieldName, const int absValueIndex) {
	lua_pushstring(L, fieldName);    // 2 [ ..., t, fieldName ]
	lua_pushvalue(L, absValueIndex); // 3 [ ..., t, fieldName, value ]
	lua_rawset(L, -3);               // 1 [ ..., t ]
}

// Expects:  1 [ ..., t ]
// Returns:  1 [ ..., t ]
static void setImmediateTableInt(lua_State *const L, const char *const fieldName, const int value) {
	lua_pushstring(L, fieldName); // 2 [ ..., t, fieldName ]
	lua_pushinteger(L, value);    // 3 [ ..., t, fieldName, value ]
	lua_rawset(L, -3);            // 1 [ ..., t ]
}

// Expects:  1 [ ..., t ]
// Returns:  1 [ ..., t ]
static void setImmediateTableBool(lua_State *const L, const char *const fieldName, const bool value) {
	lua_pushstring(L, fieldName); // 2 [ ..., t, fieldName ]
	lua_pushboolean(L, value);    // 3 [ ..., t, fieldName, value ]
	lua_rawset(L, -3);            // 1 [ ..., t ]
}

// Expects:  1 [ ..., t ]
// Returns:  1 [ ..., t ]
static void setImmediateTableUsertype(lua_State *const L, const char *const fieldName, void *const value, const char *const usertype) {
	lua_pushstring(L, fieldName);           // 2 [ ..., t, fieldName ]
	tolua_pushusertype(L, value, usertype); // 3 [ ..., t, fieldName, value ]
	lua_rawset(L, -3);                      // 1 [ ..., t ]
}

union LuaTypeValue {
	const char* string;
	lua_Integer integer;
	bool boolean;
	LuaTypeValue(const char* string) : string(string) {}
	LuaTypeValue(lua_Integer integer) : integer(integer) {}
	LuaTypeValue(bool boolean) : boolean(boolean) {}
	LuaTypeValue() {}
};

struct LuaTypeContainer {
	bool valid;
	int type;
	LuaTypeValue value;
	LuaTypeContainer(int type, LuaTypeValue value) : type(type), value(value), valid(true) {}
	LuaTypeContainer(int type) : type(type), valid(true) {}
	LuaTypeContainer() : valid(false) {}
};

LuaTypeContainer getLuaTypeContainer(lua_State* L, int index) {
	const int type = lua_type(L, index);
	switch (type) {
		case LUA_TNUMBER: return LuaTypeContainer{ type, lua_tointeger(L, index) };
		case LUA_TSTRING: return LuaTypeContainer{ type, lua_tostring(L, index) };
		case LUA_TBOOLEAN: return LuaTypeContainer{ type, static_cast<bool>(lua_toboolean(L, index)) };
	}
	return LuaTypeContainer{ type };
}

template<typename IntegerType>
static std::optional<IntegerType> getOptionalInt(lua_State* L, int index, const char* funcName) {
	switch (lua_type(L, index)) {
		case LUA_TNONE:
		case LUA_TNIL:
			return std::optional<IntegerType>{};
		default:
			return std::optional<IntegerType> { tolua_function_tointeger<IntegerType>(L, index, funcName) };
	}
}

//---------------------------------//
//          Userdata Util          //
//---------------------------------//

// Expects: n     [ ... ]
// Returns: n + 1 [ ..., t ]
void getUDAux(lua_State *const L, void *const ptr) {

	////////////////////////////////////////////////////////////
	// function EEex_GetUserDataAuxiliary(ptr)                //
	//     local auxiliary = EEex_UserDataAuxiliary[lud(lud)] //
	//     if not auxiliary then                              //
	//         auxiliary = {}                                 //
	//         EEex_UserDataAuxiliary[lud(ptr)] = auxiliary   //
	//     end                                                //
	//     return auxiliary                                   //
	// end                                                    //
	////////////////////////////////////////////////////////////

	lua_getglobal(L, "EEex_UserDataAuxiliary"); // 1 [ ..., EEex_UserDataAuxiliary ]
	lua_pushlightuserdata(L, ptr);              // 2 [ ..., EEex_UserDataAuxiliary, lud(ptr) -> lud ]
	lua_rawget(L, -2);                          // 2 [ ..., EEex_UserDataAuxiliary, EEex_UserDataAuxiliary[lud] -> t ]
	if (lua_isnil(L, -1)) {
		lua_pop(L, 1);                          // 1 [ ..., EEex_UserDataAuxiliary ]
		lua_newtable(L);                        // 2 [ ..., EEex_UserDataAuxiliary, {} -> t ]
		lua_pushlightuserdata(L, ptr);          // 3 [ ..., EEex_UserDataAuxiliary, t, lud(ptr) -> lud ]
		lua_pushvalue(L, -2);                   // 4 [ ..., EEex_UserDataAuxiliary, t, lud, t ]
		lua_rawset(L, -4);                      // 2 [ ..., EEex_UserDataAuxiliary, t ]
	}
	lua_remove(L, -2);                          // 1 [ ..., t ]
}

// Expects: n     [ ... ]
// Returns: n + 1 [ ..., castPtrUD ]
void getCastUD(lua_State* L, const char* castBaseName, const char* castFuncName, void* toCastPtr) {
	lua_getglobal(L, castFuncName);                 // 1 [ castFunc ]
	tolua_pushusertype(L, toCastPtr, castBaseName); // 2 [ castFunc, toCastPtr ]
	lua_call(L, 1, 1);                              // 1 [ castPtrUD ]
}

void registerProjVFTableType(const TCHAR* patternName, std::pair<const char*, EEex::ProjectileType> info) {
	PatternValueHandle patternHandle;
	switch (sharedState().GetPatternValue(patternName, patternHandle)) {
		case PatternValueType::SINGLE: {
			projVFTableToType.emplace(sharedState().GetSinglePatternValue(patternHandle), info);
			break;
		}
		case PatternValueType::INVALID: {
			FPrintT(TEXT("[!][EEex.dll] registerProjVFTableType() - Pattern [%s] missing, EEex will not work as expected\n"), patternName);
			break;
		}
		default: {
			FPrintT(TEXT("[!][EEex.dll] registerProjVFTableType() - [%s].Type must be SINGLE\n"), patternName);
			break;
		}
	}
}

void pushGameObjectUD(lua_State* L, CGameObject* pGameObject) {
	if (pGameObject == nullptr) {
		lua_pushnil(L);
		return;
	}
	const char* userType;
	switch (pGameObject->m_objectType) {
		case CGameObjectType::AIBASE:        userType = "CGameAIBase";      break;
		case CGameObjectType::SOUND:         userType = "CGameSound";       break;
		case CGameObjectType::CONTAINER:     userType = "CGameContainer";   break;
		case CGameObjectType::SPAWNING:      userType = "CGameSpawning";    break;
		case CGameObjectType::DOOR:          userType = "CGameDoor";        break;
		case CGameObjectType::STATIC:        userType = "CGameStatic";      break;
		case CGameObjectType::SPRITE:        userType = "CGameSprite";      break;
		case CGameObjectType::OBJECT_MARKER: userType = "CObjectMarker";    break;
		case CGameObjectType::TRIGGER:       userType = "CGameTrigger";     break;
		case CGameObjectType::TILED_OBJECT:  userType = "CGameTiledObject"; break;
		case CGameObjectType::TEMPORAL:      userType = "CGameTemporal";    break;
		case CGameObjectType::AREA_AI:       userType = "CGameAIArea";      break;
		case CGameObjectType::FIREBALL:      userType = "CGameFireball3d";  break;
		case CGameObjectType::GAME_AI:       userType = "CGameAIGame";      break;
		default:                             userType = "CGameObject";      break;
	}
	tolua_pushusertype(L, pGameObject, userType);
}

void pushProjectileUD(lua_State* L, CProjectile* pProjectile) {
	if (pProjectile == nullptr) {
		lua_pushnil(L);
		return;
	}
	const uintptr_t vfptr = *reinterpret_cast<uintptr_t*>(pProjectile);
	if (auto found = projVFTableToType.find(vfptr); found != projVFTableToType.end()) {
		tolua_pushusertype(L, pProjectile, found->second.first);
	}
	else {
		tolua_pushusertype(L, pProjectile, "CProjectile");
	}
}

//-------------------------------//
//          Engine Util          //
//-------------------------------//

EngineVal<CString> fetchStrRef(uint strref) {
	EngineVal<STR_RES> res;
	(*p_g_pBaldurChitin)->m_cTlkTable.Fetch(strref, &*res, false);
	return EngineVal<CString>(&res->szText);
}

EngineVal<CString> getEffectSourceName(CGameEffect* pEffect) {
	if (pEffect->m_sourceType == 1) {
		// Spell
		EngineVal<CSpell> spell{ pEffect->m_sourceRes };
		CResSpell* res = spell->pRes;
		if (res->Demand()) {
			return fetchStrRef(res->pHeader->genericName);
		}
	}
	else if (pEffect->m_sourceType == 2) {
		// Item
		EngineVal<CItem> item{ pEffect->m_sourceRes, 0, 0, 0, 0, 0 };
		CResItem* res = item->pRes;
		if (res->Demand()) {
			if ((pEffect->m_flags & 0x80000000) != 0) {
				return fetchStrRef(res->pHeader->identifiedName);
			}
			else {
				return fetchStrRef(res->pHeader->genericName);
			}
		}
	}
	return "Unknown";
}

void displaySpriteMessage(CGameSprite* pTarget, EngineVal<CString> message) {

	CMessageDisplayText *const pMessageDisplayText = newEngineObj<CMessageDisplayText>(
		pTarget->GetName(false), &*message, 0xBED7D7, 0xBED7D7, -1, pTarget->m_id, pTarget->m_id);

	(*p_g_pBaldurChitin)->m_cMessageHandler.AddMessage(pMessageDisplayText, false);
}

bool isSprite(CGameObject* pObject, bool allowDead = false) {
	if (pObject != nullptr && pObject->m_objectType == CGameObjectType::SPRITE) {
		return allowDead || (reinterpret_cast<CGameSprite*>(pObject)->m_baseStats.m_generalState & 0xFC0) == 0;
	}
	return false;
}

CAIScript* getScriptLevel(CGameAIBase* pAIBase, int scriptLevel) {
	switch (scriptLevel) {
		case 0: return pAIBase->m_overrideScript;
		case 1: return pAIBase->m_areaScript;
		case 2: return pAIBase->m_specificsScript;
		case 4: return pAIBase->m_classScript;
		case 5: return pAIBase->m_raceScript;
		case 6: return pAIBase->m_generalScript;
		case 7: return pAIBase->m_defaultScript;
		default: return nullptr;
	}
}

//------------------------------//
//          Input Util          //
//------------------------------//

// Parses `str` and fills `result` with the resulting integer.
// Accepts leading whitespace, and supports hexadecimal (0x)
//   and octal (leading 0) notation.
// Returns 0 on failure, 1 on success.
bool parseInt(const char *const str, int& result) {

	if (*str == '\0') {
		return false;
	}

	char* endptr;
	const long val = strtol(str, &endptr, 0);

	if (*endptr != '\0') {
		return false;
	}

	if constexpr (sizeof(long) > sizeof(int)) {
		if (val < INT_MIN || val > INT_MAX) {
			return false;
		}
	}

	result = val;
	return true;
}

//------------------------//
//          EEex          //
//------------------------//

///////////////////
// START Drawing //
///////////////////

typedef void(__cdecl *uiDrawSliceFunc)(const SDL_Rect* dr, const SDL_Rect* r, const SDL_Rect* rClip, float scaleX, float scaleY, bool wide);

void __cdecl drawSlicedRect(const slicedRect& slicedRect, SDL_Rect* bounds, int alpha, SDL_Rect* rClip) {

	const CResRef pvrzResref { slicedRect.name };
	CResPVR *const pResPVR = reinterpret_cast<CResPVR*>(p_dimmGetResObject(&pvrzResref, 0x404, false));
	pResPVR->filtering = 0x2600;

	if (pResPVR->Demand() == nullptr) {
		return;
	}

	p_DrawPushState();
	p_DrawBindTexture(pResPVR->texture);
	p_DrawEnable(DrawFeature::DRAW_TEXTURE_2D);
	p_DrawEnable(DrawFeature::DRAW_BLEND);
	p_DrawBlendFunc(DrawBlend::DRAW_SRC_ALPHA, DrawBlend::DRAW_ONE_MINUS_SRC_ALPHA);
	p_DrawColor(0xFFFFFFFF);
	p_DrawAlpha(alpha << 0x18);

	const float scaleX = static_cast<float>(pResPVR->size.cx) / slicedRect.d.x;
	const float scaleY = static_cast<float>(pResPVR->size.cy) / slicedRect.d.y;

	// Draw Center

	SDL_Rect drawRect { bounds };

	if ((slicedRect.flags & 2) == 0) {
		// Normal
		drawRect.x += slicedRect.l.w;
		drawRect.y += slicedRect.t.h;
		drawRect.w -= slicedRect.l.w + slicedRect.r.w;
		drawRect.h -= slicedRect.t.h + slicedRect.b.h;
	}
	else {
		// Ugly hack for the tooltip box
		drawRect.x += (slicedRect.l.w + (slicedRect.l.w < 0 ? 3 : 0)) / 4;
		drawRect.y += (slicedRect.t.h + (slicedRect.t.h < 0 ? 3 : 0)) / 4;

		drawRect.w -=
			  (slicedRect.l.w + (slicedRect.l.w < 0 ? 3 : 0)) / 4
			+ (slicedRect.r.w + (slicedRect.r.w < 0 ? 3 : 0)) / 4;

		drawRect.h -=
			  (slicedRect.t.h + (slicedRect.t.h < 0 ? 3 : 0)) / 4
			+ (slicedRect.b.h + (slicedRect.b.h < 0 ? 3 : 0)) / 4;
	}

	p_drawSlice(&drawRect, &slicedRect.c, rClip, scaleX, scaleY, false);

	// Calculate side flags...

	int tileStartAdjust;
	uiDrawSliceFunc uiDrawSliceFunc;

	if ((slicedRect.flags & 1) == 0) {
		tileStartAdjust = 0;           // Normal positioning
		uiDrawSliceFunc = p_drawSlice; // Strech sides
	}
	else {
		tileStartAdjust = slicedRect.tl.w / 2; // Sink into corner pieces
		uiDrawSliceFunc = p_drawSliceSide;     // Tile sides
	}

	const int tileLengthAdjust = tileStartAdjust * 2;

	// Draw Top
	drawRect.x = bounds->x + slicedRect.tl.w - tileStartAdjust;
	drawRect.y = bounds->y + slicedRect.t.y;
	drawRect.w = bounds->w - slicedRect.tl.w - slicedRect.tr.w + tileLengthAdjust;
	drawRect.h = slicedRect.t.h;
	uiDrawSliceFunc(&drawRect, &slicedRect.t, rClip, scaleX, scaleY, true);

	// Draw Right
	drawRect.x = bounds->x + bounds->w - slicedRect.r.w;
	drawRect.y = bounds->y + slicedRect.tl.h - tileStartAdjust;
	drawRect.w = slicedRect.r.w;
	drawRect.h = bounds->h - slicedRect.tr.h - slicedRect.br.h + tileLengthAdjust;
	uiDrawSliceFunc(&drawRect, &slicedRect.r, rClip, scaleX, scaleY, false);

	// Draw Bottom
	drawRect.x = bounds->x + slicedRect.bl.w - tileStartAdjust;
	drawRect.y = bounds->y + bounds->h - slicedRect.b.h;
	drawRect.w = bounds->w - slicedRect.tl.w - slicedRect.tr.w + tileLengthAdjust;
	drawRect.h = slicedRect.b.h;
	uiDrawSliceFunc(&drawRect, &slicedRect.b, rClip, scaleX, scaleY, true);

	// Draw Left
	drawRect.x = bounds->x;
	drawRect.y = bounds->y + slicedRect.tl.h - tileStartAdjust;
	drawRect.w = slicedRect.l.w;
	drawRect.h = bounds->h - slicedRect.tr.h - slicedRect.br.h + tileLengthAdjust;
	uiDrawSliceFunc(&drawRect, &slicedRect.l, rClip, scaleX, scaleY, false);

	// Draw Top-Left
	drawRect.x = bounds->x + slicedRect.tl.x;
	drawRect.y = bounds->y + slicedRect.tl.y;
	drawRect.w = slicedRect.tl.w;
	drawRect.h = slicedRect.tl.h;
	p_drawSlice(&drawRect, &slicedRect.tl, rClip, scaleX, scaleY, false);

	// Draw Top-Right
	drawRect.x = bounds->x + bounds->w - slicedRect.tr.w;
	drawRect.y = bounds->y + slicedRect.tr.y;
	drawRect.w = slicedRect.tr.w;
	drawRect.h = slicedRect.tr.h;
	p_drawSlice(&drawRect, &slicedRect.tr, rClip, scaleX, scaleY, false);

	// Draw Bottom-Right
	drawRect.x = bounds->x + bounds->w - slicedRect.br.w;
	drawRect.y = bounds->y + bounds->h - slicedRect.br.h;
	drawRect.w = slicedRect.br.w;
	drawRect.h = slicedRect.br.h;
	p_drawSlice(&drawRect, &slicedRect.br, rClip, scaleX, scaleY, false);

	// Draw Bottom-Left
	drawRect.x = bounds->x + slicedRect.bl.x;
	drawRect.y = bounds->y + bounds->h - slicedRect.bl.h;
	drawRect.w = slicedRect.bl.w;
	drawRect.h = slicedRect.bl.h;
	p_drawSlice(&drawRect, &slicedRect.bl, rClip, scaleX, scaleY, false);

	p_DrawPopState();
}

void drawSlicedRectNum(int rectNum, SDL_Rect* bounds, int alpha, SDL_Rect* rClip) {

	if (rectNum < 0 || rectNum > 5) {
		rectNum = 0;
	}

	const slicedRect& slicedRect = (*p_slicedRects)[rectNum];
	drawSlicedRect(slicedRect, bounds, alpha, rClip);
}

// Expects: 4 [ rectNum, bounds, alpha, rClip ]
// Returns: 0 [ ]
void EEex::DrawSlicedRectNum(lua_State* L) {

	for (int i = lua_gettop(L); i < 4; ++i) {
		lua_pushnil(L);
	}

	/////////////
	// rectNum //
	/////////////

	if (lua_type(L, 1) != LUA_TNUMBER) {
		luaL_error(L, "[EEex.dll] EEex::DrawSlicedRectNum() - arg 1 (rectNum) must be a number");
		return;
	}
	const int rectNum = static_cast<int>(lua_tointeger(L, 1));

	////////////
	// bounds //
	////////////

	if (lua_type(L, 2) != LUA_TTABLE) {
		luaL_error(L, "[EEex.dll] EEex::DrawSlicedRectNum() - arg 2 (bounds) must be a table");
		return;
	}

	SDL_Rect bounds { 0, 0, 0, 0 };

	lua_rawgeti(L, 2, 1);
	if (lua_type(L, -1) != LUA_TNUMBER) {
		luaL_error(L, "[EEex.dll] EEex::DrawSlicedRectNum() - arg 2, index 1 (bounds.x) must be a number");
		return;
	}
	bounds.x = static_cast<int>(lua_tointeger(L, -1));

	lua_rawgeti(L, 2, 2);
	if (lua_type(L, -1) != LUA_TNUMBER) {
		luaL_error(L, "[EEex.dll] EEex::DrawSlicedRectNum() - arg 2, index 2 (bounds.y) must be a number");
		return;
	}
	bounds.y = static_cast<int>(lua_tointeger(L, -1));

	lua_rawgeti(L, 2, 3);
	if (lua_type(L, -1) != LUA_TNUMBER) {
		luaL_error(L, "[EEex.dll] EEex::DrawSlicedRectNum() - arg 2, index 3 (bounds.w) must be a number");
		return;
	}
	bounds.w = static_cast<int>(lua_tointeger(L, -1));

	lua_rawgeti(L, 2, 4);
	if (lua_type(L, -1) != LUA_TNUMBER) {
		luaL_error(L, "[EEex.dll] EEex::DrawSlicedRectNum() - arg 2, index 4 (bounds.h) must be a number");
		return;
	}
	bounds.h = static_cast<int>(lua_tointeger(L, -1));

	///////////
	// alpha //
	///////////

	int alpha = 255;
	if (const int type = lua_type(L, 3); type == LUA_TNUMBER) {
		alpha = static_cast<int>(lua_tointeger(L, 3));
	}
	else if (type != LUA_TNIL) {
		luaL_error(L, "[EEex.dll] EEex::DrawSlicedRectNum() - arg 3 (alpha) must be a number or nil");
		return;
	}

	///////////
	// rClip //
	///////////

	SDL_Rect rClip { bounds };

	if (const int type = lua_type(L, 4); type == LUA_TTABLE) {

		lua_rawgeti(L, 4, 1);
		if (lua_type(L, -1) != LUA_TNUMBER) {
			luaL_error(L, "[EEex.dll] EEex::DrawSlicedRectNum() - arg 4, index 1 (rClip.x) must be a number");
			return;
		}
		rClip.x = static_cast<int>(lua_tointeger(L, -1));

		lua_rawgeti(L, 4, 2);
		if (lua_type(L, -1) != LUA_TNUMBER) {
			luaL_error(L, "[EEex.dll] EEex::DrawSlicedRectNum() - arg 4, index 2 (rClip.y) must be a number");
			return;
		}
		rClip.y = static_cast<int>(lua_tointeger(L, -1));

		lua_rawgeti(L, 4, 3);
		if (lua_type(L, -1) != LUA_TNUMBER) {
			luaL_error(L, "[EEex.dll] EEex::DrawSlicedRectNum() - arg 4, index 3 (rClip.w) must be a number");
			return;
		}
		rClip.w = static_cast<int>(lua_tointeger(L, -1));

		lua_rawgeti(L, 4, 4);
		if (lua_type(L, -1) != LUA_TNUMBER) {
			luaL_error(L, "[EEex.dll] EEex::DrawSlicedRectNum() - arg 4, index 4 (rClip.h) must be a number");
			return;
		}
		rClip.h = static_cast<int>(lua_tointeger(L, -1));
	}
	else if (type != LUA_TNIL) {
		luaL_error(L, "[EEex.dll] EEex::DrawSlicedRectNum() - arg 4 (rClip) must be a table or nil");
		return;
	}

	/////////////
	// Do Call //
	/////////////

	drawSlicedRectNum(rectNum, &bounds, alpha, &rClip);
}

bool readRectTable(lua_State* L, const char* funcName, int argIndex, const char* fieldName, int tIndex, SDL_Rect& rectOut, bool allowNil = false) {

	tIndex = lua_absindex(L, tIndex);

	if (const int type = lua_type(L, tIndex); allowNil && type == LUA_TNIL) {
		return false;
	}
	else if (type != LUA_TTABLE) {
		luaL_error(L, "[EEex.dll] %s() - arg %d (%s) must be a table", funcName, argIndex, fieldName);
		return false;
	}

	lua_rawgeti(L, tIndex, 1);
	if (lua_type(L, -1) != LUA_TNUMBER) {
		luaL_error(L, "[EEex.dll] %s() - arg %d, index 1 (%s.x) must be a number", funcName, argIndex, fieldName);
		return false;
	}
	rectOut.x = static_cast<int>(lua_tointeger(L, -1));

	lua_rawgeti(L, tIndex, 2);
	if (lua_type(L, -1) != LUA_TNUMBER) {
		luaL_error(L, "[EEex.dll] %s() - arg %d, index 2 (%s.y) must be a number", funcName, argIndex, fieldName);
		return false;
	}
	rectOut.y = static_cast<int>(lua_tointeger(L, -1));

	lua_rawgeti(L, tIndex, 3);
	if (lua_type(L, -1) != LUA_TNUMBER) {
		luaL_error(L, "[EEex.dll] %s() - arg %d, index 3 (%s.w) must be a number", funcName, argIndex, fieldName);
		return false;
	}
	rectOut.w = static_cast<int>(lua_tointeger(L, -1));

	lua_rawgeti(L, tIndex, 4);
	if (lua_type(L, -1) != LUA_TNUMBER) {
		luaL_error(L, "[EEex.dll] %s() - arg %d, index 4 (%s.h) must be a number", funcName, argIndex, fieldName);
		return false;
	}
	rectOut.h = static_cast<int>(lua_tointeger(L, -1));
	return true;
}

bool readTableRectTable(lua_State* L, const char* funcName, const char* fieldName, int tIndex, SDL_Rect& rectOut, bool allowNil = false) {
	lua_pushstring(L, fieldName);
	lua_rawget(L, tIndex);
	return readRectTable(L, funcName, tIndex, fieldName, -1, rectOut, allowNil);
}

bool readPointTable(lua_State* L, const char* funcName, int argIndex, const char* fieldName, int tIndex, SDL_Point& pointOut, bool allowNil = false) {

	tIndex = lua_absindex(L, tIndex);

	if (const int type = lua_type(L, tIndex); allowNil && type == LUA_TNIL) {
		return false;
	}
	else if (type != LUA_TTABLE) {
		luaL_error(L, "[EEex.dll] %s() - arg %d (%s) must be a table", funcName, argIndex, fieldName);
		return false;
	}

	lua_rawgeti(L, tIndex, 1);
	if (lua_type(L, -1) != LUA_TNUMBER) {
		luaL_error(L, "[EEex.dll] %s() - arg %d, index 1 (%s.x) must be a number", funcName, argIndex, fieldName);
		return false;
	}
	pointOut.x = static_cast<int>(lua_tointeger(L, -1));

	lua_rawgeti(L, tIndex, 2);
	if (lua_type(L, -1) != LUA_TNUMBER) {
		luaL_error(L, "[EEex.dll] %s() - arg %d, index 2 (%s.y) must be a number", funcName, argIndex, fieldName);
		return false;
	}
	pointOut.y = static_cast<int>(lua_tointeger(L, -1));
	return true;
}

bool readTablePointTable(lua_State* L, const char* funcName, const char* fieldName, int tIndex, SDL_Point& pointOut, bool allowNil = false) {
	lua_pushstring(L, fieldName);
	lua_rawget(L, tIndex);
	return readPointTable(L, funcName, tIndex, fieldName, -1, pointOut, allowNil);
}

bool readTableStringCopy(lua_State* L, const char* funcName, const char* fieldName, int tIndex, const char*& stringOut, bool allowNil = false) {

	lua_pushstring(L, fieldName);
	lua_rawget(L, tIndex);

	if (const int type = lua_type(L, -1); allowNil && type == LUA_TNIL) {
		return false;
	}
	else if (type != LUA_TSTRING) {
		luaL_error(L, "[EEex.dll] %s() - arg %d (%s) must be a string", funcName, tIndex, fieldName);
		return false;
	}

	const char* str = lua_tostring(L, -1);
	const size_t strLen = strlen(str) + 1;
	char* strCopy = new char[strLen];
	memcpy(strCopy, str, strLen);

	stringOut = strCopy;
	return true;
}

bool readTableInt(lua_State* L, const char* funcName, const char* fieldName, int tIndex, int& intOut, bool allowNil = false) {

	lua_pushstring(L, fieldName);
	lua_rawget(L, tIndex);

	if (const int type = lua_type(L, -1); allowNil && type == LUA_TNIL) {
		return false;
	}
	else if (type != LUA_TNUMBER) {
		luaL_error(L, "[EEex.dll] %s() - arg %d (%s) must be a number", funcName, tIndex, fieldName);
		return false;
	}

	intOut = static_cast<int>(lua_tointeger(L, -1));
	return true;
}

std::unordered_map<std::string, slicedRect> rectInfos{};

void EEex::RegisterSlicedRect(lua_State* L) {

	//////////////
	// rectName //
	//////////////

	if (lua_type(L, 1) != LUA_TSTRING) {
		luaL_error(L, "[EEex.dll] EEex::RegisterSlicedRect() - arg 1 (rectName) must be a string");
		return;
	}

	const char* rectName = lua_tostring(L, 1);

	//////////////
	// rectInfo //
	//////////////

	slicedRect& slicedRect = rectInfos[rectName];
	readTableRectTable(  L, "EEex::RegisterSlicedRect", "topLeft",     2, slicedRect.tl    );
	readTableRectTable(  L, "EEex::RegisterSlicedRect", "top",         2, slicedRect.t     );
	readTableRectTable(  L, "EEex::RegisterSlicedRect", "topRight",    2, slicedRect.tr    );
	readTableRectTable(  L, "EEex::RegisterSlicedRect", "right",       2, slicedRect.r     );
	readTableRectTable(  L, "EEex::RegisterSlicedRect", "bottomRight", 2, slicedRect.br    );
	readTableRectTable(  L, "EEex::RegisterSlicedRect", "bottom",      2, slicedRect.b     );
	readTableRectTable(  L, "EEex::RegisterSlicedRect", "bottomLeft",  2, slicedRect.bl    );
	readTableRectTable(  L, "EEex::RegisterSlicedRect", "left",        2, slicedRect.l     );
	readTableRectTable(  L, "EEex::RegisterSlicedRect", "center",      2, slicedRect.c     );
	readTablePointTable( L, "EEex::RegisterSlicedRect", "dimensions",  2, slicedRect.d     );
	readTableStringCopy( L, "EEex::RegisterSlicedRect", "resref",      2, slicedRect.name  );
	readTableInt(        L, "EEex::RegisterSlicedRect", "flags",       2, slicedRect.flags );
}

// Expects: 4 [ rectName, bounds, alpha, rClip ]
void EEex::DrawSlicedRect(lua_State* L) {

	for (int i = lua_gettop(L); i < 4; ++i) {
		lua_pushnil(L);
	}

	//////////////
	// rectName //
	//////////////

	if (lua_type(L, 1) != LUA_TSTRING) {
		luaL_error(L, "[EEex.dll] EEex::DrawSlicedRect() - arg 1 (rectName) must be a string");
		return;
	}

	slicedRect* rectInfo;

	if (auto rectInfoPair = rectInfos.find(lua_tostring(L, 1)); rectInfoPair != rectInfos.end()) {
		rectInfo = &rectInfoPair->second;
	}
	else {
		luaL_error(L, "[EEex.dll] EEex::DrawSlicedRect() - arg 1 (rectName) not registered");
		return;
	}

	////////////
	// bounds //
	////////////

	SDL_Rect bounds;
	readRectTable(L, "EEex::DrawSlicedRect", 2, "bounds", 2, bounds);

	///////////
	// alpha //
	///////////

	int alpha = 255;
	if (const int type = lua_type(L, 3); type == LUA_TNUMBER) {
		alpha = static_cast<int>(lua_tointeger(L, 3));
	}
	else if (type != LUA_TNIL) {
		luaL_error(L, "[EEex.dll] EEex::DrawSlicedRect() - arg 3 (alpha) must be a number or nil");
		return;
	}

	///////////
	// rClip //
	///////////

	SDL_Rect rClip;
	if (!readRectTable(L, "EEex::DrawSlicedRect", 4, "rClip", 4, rClip, true)) {
		rClip = bounds;
	}

	drawSlicedRect(*rectInfo, &bounds, alpha, &rClip);
}

/////////////////
// END Drawing //
/////////////////

static void adjustFakeAttackRoll(
	// In
	CGameSprite* pThis, CGameSprite* target, CItem* curWeaponIn, int curAttackNum, int leftHand,
	// Out
	short* nAttackRollModOut, short *nTHAC0VsACDiffOut, CString* sFeedbackString)
{
	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;
	CInfGame *const pGame = pChitin->m_pObjectGame;

	EngineVal<CString> sFormatString{};

	union { int intVal; short shortVal; } nCurModifiedAttackRoll;
	nCurModifiedAttackRoll.intVal = *nAttackRollModOut;

	////////////////////////
	// Get weapon ability //
	////////////////////////

	curWeaponIn->Demand();
	const Item_ability_st *const pWeaponAbility = curWeaponIn->GetAbility(curAttackNum);
	const Item_ability_st *const pEffectiveWeaponAbility = pWeaponAbility != nullptr
		? pWeaponAbility
		: CGameSprite::p_DEFAULT_ATTACK;

	/////////////////////
	// Damage type mod //
	/////////////////////

	int nDamageTypeMod = 0;

	switch (pEffectiveWeaponAbility->damageType)
	{
		case 1:
		{
			nDamageTypeMod = target->GetActiveStats()->m_nACPiercingMod;
			break;
		}
		case 2:
		case 5:
		{
			nDamageTypeMod = target->GetActiveStats()->m_nACCrushingMod;
			break;
		}
		case 3:
		{
			nDamageTypeMod = target->GetActiveStats()->m_nACSlashingMod;
			break;
		}
		case 4:
		{
			nDamageTypeMod = target->GetActiveStats()->m_nACMissileMod;
			break;
		}
		case 6:
		case 7:
		case 8:
		{
			short* pFirstMod = nullptr;
			short* pSecondMod = nullptr;

			switch (pEffectiveWeaponAbility->damageType)
			{
				case 6:
				{
					pFirstMod = &target->GetActiveStats()->m_nACCrushingMod;
					pSecondMod = &target->GetActiveStats()->m_nACPiercingMod;
					break;
				}
				case 7:
				{
					pFirstMod = &target->GetActiveStats()->m_nACSlashingMod;
					pSecondMod = &target->GetActiveStats()->m_nACPiercingMod;
					break;
				}
				case 8:
				{
					pFirstMod = &target->GetActiveStats()->m_nACSlashingMod;
					pSecondMod = &target->GetActiveStats()->m_nACCrushingMod;
					break;
				}
			}

			nDamageTypeMod = (std::max)(*pFirstMod, *pSecondMod);
		}
	}

	nCurModifiedAttackRoll.intVal += nDamageTypeMod;
	sFormatString->Format(" +SpecialAC:%d", nDamageTypeMod);
	*sFeedbackString += sFormatString;

	///////////////
	// Hit bonus //
	///////////////

	nCurModifiedAttackRoll.shortVal += pThis->GetActiveStats()->m_nHitBonus;

	sFormatString->Format(" +HitMod:%d", pThis->GetActiveStats()->m_nHitBonus);
	*sFeedbackString += sFormatString;

	///////////////////////////
	// Attack of Opportunity //
	///////////////////////////

	const byte nAbilityType = static_cast<byte>(pEffectiveWeaponAbility->type);
	const bool bAllowAttackOfOpportunity = nAbilityType != 2 && nAbilityType != 4 && (pThis->m_equipment.m_selectedWeapon != 10 || pThis->virtual_GetAIType()->m_Class == 20);

	if (bAllowAttackOfOpportunity && target->m_equipment.m_selectedWeapon == 10 && target->virtual_GetAIType()->m_Class != 20)
	{
		nCurModifiedAttackRoll.intVal += 4;
		*sFormatString = " +Attack of Opportunity:4";
	}
	else
	{
		CItem *const pTargetWeapon = target->m_equipment.m_items[target->m_equipment.m_selectedWeapon];

		if (pTargetWeapon == nullptr)
		{
			if (!bAllowAttackOfOpportunity)
			{
				*sFormatString = " +Attack of Opportunity:0";
			}
			else
			{
				nCurModifiedAttackRoll.intVal += 4;
				*sFormatString = " +Attack of Opportunity:4";
			}
		}
		else
		{
			pTargetWeapon->Demand();
			Item_ability_st *const pTargetWeaponAbility = pTargetWeapon->GetAbility(target->m_equipment.m_selectedWeaponAbility);

			if (bAllowAttackOfOpportunity && (pTargetWeaponAbility == nullptr || static_cast<byte>(pTargetWeaponAbility->type) == 2 || static_cast<byte>(pTargetWeaponAbility->type) == 4))
			{
				nCurModifiedAttackRoll.intVal += 4;
				*sFormatString = " +Attack of Opportunity:4";
			}
			else
			{
				*sFormatString = " +Attack of Opportunity:0";
			}
		}
	}

	*sFeedbackString += sFormatString;

	/////////////
	// Berserk //
	/////////////

	if ((pThis->GetActiveStats()->m_generalState & 2) == 0)
	{
		*sFormatString = " +Berserk:0";
	}
	else
	{
		nCurModifiedAttackRoll.intVal += 2;
		*sFormatString = " +Berserk:2";
	}

	*sFeedbackString += sFormatString;

	///////////////////
	// Hand modifier //
	///////////////////

	nDamageTypeMod = pThis->m_bAllowEffectListCall;

	if (leftHand == 0)
	{
		nCurModifiedAttackRoll.shortVal += pThis->GetActiveStats()->m_THAC0BonusRight;

		sFormatString->Format(" +Right:%d (%d)", static_cast<short>(pThis->GetActiveStats()->m_THAC0BonusRight), pThis->m_hitBonusesRight);
		*sFeedbackString += sFormatString;
	}
	else
	{
		nCurModifiedAttackRoll.shortVal += pThis->GetActiveStats()->m_THAC0BonusLeft;

		sFormatString->Format(" +Left:%d (%d)", static_cast<short>(pThis->GetActiveStats()->m_THAC0BonusLeft), pThis->m_hitBonusesLeft);
		*sFeedbackString += sFormatString;
	}

	/////////////////////////////////
	// Attacking from invisibility //
	/////////////////////////////////

	int nInvisibilityBonus = 0;

	if (static_cast<byte>(pEffectiveWeaponAbility->type) != 2)
	{
		if ((pThis->GetActiveStats()->m_generalState & 0x10) != 0)
		{
			nCurModifiedAttackRoll.shortVal += 4;
			nInvisibilityBonus = 4;

			//////////////////////////////////////////////////////////////////////////////////
			// Negate target's dexterity bonus to AC if invisible + capable of backstabbing //
			//////////////////////////////////////////////////////////////////////////////////

			if (pThis->GetActiveStats()->m_nBackstabDamageMultiplier > 1)
			{
				const CString *const sTargetDexterityACBonus = pGame->m_ruleTables.m_tDexterityMod.GetAt(2, target->GetActiveStats()->m_nDEX);

				int nTargetDexterityACBonus;
				sscanf(sTargetDexterityACBonus->m_pchData, "%d", &nTargetDexterityACBonus);

				*nTHAC0VsACDiffOut += nTargetDexterityACBonus; // TODO: No feedback
			}
		}
	}

	sFormatString->Format(" +Invisible:%d", nInvisibilityBonus);
	*sFeedbackString += sFormatString;

	////////////////////////////////
	// Attacking invisible target //
	////////////////////////////////

	if (!pThis->virtual_GetCanSeeInvisible() && ((target->GetActiveStats()->m_generalState & 0x10) != 0 || (target->GetActiveStats()->m_generalState & 0x400000) != 0))
	{
		nCurModifiedAttackRoll.shortVal -= 4;
		*sFormatString = " +Invisible Target:-4";
	}
	else
	{
		*sFormatString = " +Invisible Target:0";
	}

	*sFeedbackString += sFormatString;

	///////////
	// Range //
	///////////

	if (static_cast<byte>(pEffectiveWeaponAbility->type) == 2)
	{
		const int nSearchXDiff = pThis->m_pos.x / 16 - target->m_pos.x / 16;
		const int nSearchYDiff = pThis->m_pos.y / 12 - target->m_pos.y / 12;

		const byte nPersonalSpace = (pThis->m_animation.m_overrides & 4) == 0
			? pThis->m_animation.m_animation->virtual_GetPersonalSpace()
			: pThis->m_animation.m_personalSpace;

		const byte nTargetPersonalSpace = (target->m_animation.m_overrides & 4) == 0
			? target->m_animation.m_animation->virtual_GetPersonalSpace()
			: target->m_animation.m_personalSpace;

		const byte nPersonalSpaceSum = ((nTargetPersonalSpace - 1) / 2) + ((nPersonalSpace - 1) / 2) - 1;
		const int nDistanceSquared = (nSearchYDiff * nSearchYDiff + nSearchXDiff * nSearchXDiff) - nPersonalSpaceSum;

		if (nDistanceSquared < 4 * 4)
		{
			nCurModifiedAttackRoll.shortVal -= 8;
			*sFormatString = " +Range:-8";
		}
		else if (nDistanceSquared <= 64 * 64)
		{
			if (nDistanceSquared <= 32 * 32)
			{
				*sFormatString = " +Range:0";
			}
			else
			{
				nCurModifiedAttackRoll.shortVal -= 2;
				*sFormatString = " +Range:-2";
			}
		}
		else
		{
			nCurModifiedAttackRoll.shortVal -= 5;
			*sFormatString = " +Range:-5";
		}
	}
	else
	{
		*sFormatString = " +Range:0";
	}

	*sFeedbackString += sFormatString;

	////////////////
	// Hated race //
	////////////////

	if
	(
		target->m_typeAI.m_Race == pThis->GetActiveStats()->m_nHatedRace
		&&
		(
			pThis->m_typeAI.m_Class == 12 // RANGER
			||
			pThis->m_typeAI.m_Class == 18 // CLERIC_RANGER
		)
	)
	{
		nCurModifiedAttackRoll.intVal += 4;
		*sFormatString = " +Hated Race:4";
	}
	else
	{
		*sFormatString = " +Hated Race:0";
	}

	*sFeedbackString += sFormatString;

	//////////////////
	// To hit bonus //
	//////////////////

	const short nToHitBonus = static_cast<short>(pThis->GetActiveStats()->m_cToHitBonusList.GetBonus(target->virtual_GetAIType()));
	nCurModifiedAttackRoll.intVal += nToHitBonus;

	sFormatString->Format(" +Special Target:%d", nToHitBonus);
	*sFeedbackString += sFormatString;

	//////////////////////
	// Protection bonus //
	//////////////////////

	const short nProtectionBonus = static_cast<short>(target->GetActiveStats()->m_cProtectionList.GetBonus(pThis->virtual_GetAIType()));
	nCurModifiedAttackRoll.intVal -= nProtectionBonus;

	sFormatString->Format(" +Protections:%d", -nProtectionBonus);
	*sFeedbackString += sFormatString;

	////////////
	// Return //
	////////////

	*nAttackRollModOut = nCurModifiedAttackRoll.shortVal;
}

static bool fakeAttackRoll(
	// In
	CGameSprite* pThis, CGameSprite* target, CItem* curWeaponIn, int curAttackNum, int leftHand,
	// Out
	int* criticalTypeOut, CString* sFeedbackString)
{
	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;
	CInfGame *const pGame = pChitin->m_pObjectGame;

	EngineVal<CString> sFormatString{};

	////////////
	// Weapon //
	////////////

	curWeaponIn->Demand();
	const Item_ability_st *const pWeaponAbility = curWeaponIn->GetAbility(curAttackNum);
	const Item_ability_st *const pEffectiveWeaponAbility = pWeaponAbility != nullptr
		? pWeaponAbility
		: CGameSprite::p_DEFAULT_ATTACK;

	///////////////
	// Auto hit? //
	///////////////

	bool bAutoHit = false;

	if (pEffectiveWeaponAbility->thac0Bonus == 0x7FFF)
	{
		bAutoHit = true;
		*sFeedbackString += "+Auto-Hit:Weapon ";
	}

	if ((target->GetActiveStats()->m_generalState & 0x20) != 0)
	{
		bAutoHit = true;
		*sFeedbackString += "+Auto-Hit:Target Helpless ";
	}

	if (pGame->m_nTimeStop != 0 && pGame->m_nTimeStopCaster != target->m_id && !target->GetActiveStats()->m_bImmuneToTimeStop)
	{
		bAutoHit = true;
		*sFeedbackString += "+Auto-Hit:Time Stop ";
	}

	//////////
	// Roll //
	//////////

	const short nD20Roll = static_cast<short>(CUtil::UtilRandInt(20, 0) + 1);

	sFormatString->Format("Roll:%d", nD20Roll);
	*sFeedbackString += sFormatString;

	//////////
	// Luck //
	//////////

	short nAdjustedRoll = std::clamp(static_cast<short>(nD20Roll + pThis->GetActiveStats()->m_nLuck), static_cast<short>(1), static_cast<short>(20));

	sFormatString->Format(" +Luck:%d", nAdjustedRoll - nD20Roll);
	*sFeedbackString += sFormatString;

	/////////////////
	// Adjust roll //
	/////////////////

	short nTHAC0VsACDiff = pThis->GetActiveStats()->m_nTHAC0 - target->GetActiveStats()->m_nArmorClass;
	adjustFakeAttackRoll(pThis, target, curWeaponIn, curAttackNum, leftHand, &nAdjustedRoll, &nTHAC0VsACDiff, sFeedbackString);

	////////////////////////////////
	// Check critical hit or miss //
	////////////////////////////////

	bool bHit = bAutoHit || nAdjustedRoll >= nTHAC0VsACDiff;
	int nCriticalType = 0;

	if (!bAutoHit)
	{
		const ushort nItemType = curWeaponIn->pRes->pHeader->itemType;
		const int nCriticalHitValue = pThis->GetActiveStats()->GetCriticalValue(leftHand, nItemType, static_cast<byte>(pEffectiveWeaponAbility->type), 0);

		if (nD20Roll >= 20 - nCriticalHitValue)
		{
			//////////////
			// Crit hit //
			//////////////

			bHit = true;

			if (!target->ShouldAvertCriticalHit())
			{
				nCriticalType = 1;
			}
		}
		else
		{
			const int nCriticalMissValue = pThis->GetActiveStats()->GetCriticalValue(leftHand, nItemType, static_cast<byte>(pEffectiveWeaponAbility->type), 1);

			if (nD20Roll <= 1 + nCriticalMissValue)
			{
				///////////////
				// Crit miss //
				///////////////

				bHit = false;
				nCriticalType = -1;
			}
		}
	}

	*criticalTypeOut = nCriticalType;
	return bHit;
}

static int getAttackChance(
	// In
	CGameSprite* pThis, CGameSprite* target, CItem* curWeaponIn, int curAttackNum, int leftHand,
	// Out
	CString* sFeedbackString)
{
	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;
	CInfGame *const pGame = pChitin->m_pObjectGame;

	EngineVal<CString> sFormatString{};

	////////////
	// Weapon //
	////////////

	curWeaponIn->Demand();
	const Item_ability_st *const pWeaponAbility = curWeaponIn->GetAbility(curAttackNum);
	const Item_ability_st *const pEffectiveWeaponAbility = pWeaponAbility != nullptr
		? pWeaponAbility
		: CGameSprite::p_DEFAULT_ATTACK;

	///////////////
	// Auto hit? //
	///////////////

	bool bAutoHit = false;

	if (pEffectiveWeaponAbility->thac0Bonus == 0x7FFF)
	{
		bAutoHit = true;
		*sFeedbackString += "+Auto-Hit:Weapon Ability ";
	}

	if ((target->GetActiveStats()->m_generalState & 0x20) != 0)
	{
		bAutoHit = true;
		*sFeedbackString += "+Auto-Hit:Target Helpless ";
	}

	if (pGame->m_nTimeStop != 0 && pGame->m_nTimeStopCaster != target->m_id && !target->GetActiveStats()->m_bImmuneToTimeStop)
	{
		bAutoHit = true;
		*sFeedbackString += "+Auto-Hit:Time Stop ";
	}

	/////////////////
	// Adjust roll //
	/////////////////

	short nRollModifiers = 0;
	short nTHAC0VsACDiff = pThis->GetActiveStats()->m_nTHAC0 - target->GetActiveStats()->m_nArmorClass;

	adjustFakeAttackRoll(pThis, target, curWeaponIn, curAttackNum, leftHand, &nRollModifiers, &nTHAC0VsACDiff, sFeedbackString);

	//////////////////////////////////////////////////
	// Calculate base probability without criticals //
	//////////////////////////////////////////////////

	const int nNeededRoll = bAutoHit ? 1 : nTHAC0VsACDiff - nRollModifiers;

	int nHitProbability = 0;
	int nDiceLuckContribution = 0;

	if (nNeededRoll <= 1) // [inf, 1]
	{
		nHitProbability = 100;
	}
	else if (nNeededRoll <= 20) // [2, 20]
	{
		const int nDiceProbWithoutLuck = 21 - nNeededRoll; // [1, 19]
		const int nDiceProbWithLuck = std::clamp(nDiceProbWithoutLuck + pThis->GetActiveStats()->m_nLuck, 0, 20);

		nHitProbability = nDiceProbWithLuck * 5;
		nDiceLuckContribution = nDiceProbWithLuck - nDiceProbWithoutLuck;
	}

	sFormatString->Format(" +Luck:%d", nDiceLuckContribution);
	*sFeedbackString += sFormatString;

	////////////////////////////////
	// Check critical hit or miss //
	////////////////////////////////

	if (!bAutoHit)
	{
		const ushort nItemType = curWeaponIn->pRes->pHeader->itemType;

		//////////////
		// Crit hit //
		//////////////

		const int nCriticalHitValue = pThis->GetActiveStats()->GetCriticalValue(leftHand, nItemType, static_cast<byte>(pEffectiveWeaponAbility->type), 0) + 1;

		const int nCritHitChance = (std::min)(5 * nCriticalHitValue, 100);
		nHitProbability = (std::max)(nCritHitChance, nHitProbability);

		///////////////
		// Crit miss //
		///////////////

		const int nCriticalMissValue = pThis->GetActiveStats()->GetCriticalValue(leftHand, nItemType, static_cast<byte>(pEffectiveWeaponAbility->type), 1) + 1;

		const int nCritMissChance = (std::min)(5 * nCriticalMissValue, 100 - nCritHitChance);
		nHitProbability = (std::min)(nHitProbability, 100 - nCritMissChance);
	}

	return nHitProbability;
}

bool EEex::CanAttackWithLeftHand(CGameSprite* pSprite)
{
	CItem *const pLeftHandItem = pSprite->m_equipment.m_items[9];

	if (pLeftHandItem == nullptr)
	{
		return false;
	}

	const ushort nLeftHandItemType = pLeftHandItem->GetItemType();

	if (nLeftHandItemType == 12 /* Shield */ || pSprite->DisableOffhand(nLeftHandItemType))
	{
		return false;
	}

	CItem *const pMagicWeapon = pSprite->m_equipment.m_items[34];

	if (pSprite->m_equipment.m_selectedWeapon == 34 && (pMagicWeapon->GetFlagsFile() & 0x2000) != 0) // Forbid off-hand weapon (13)
	{
		return false;
	}

	return true;
}

void EEex::FakeAttackRoll(lua_State* L, CGameSprite* source, CGameSprite* target, CItem* curWeaponIn, int curAttackNum, int leftHand)
{
	int nCriticalType;
	EngineVal<CString> sFeedbackString {};

	const bool bHit = fakeAttackRoll(source, target, curWeaponIn, curAttackNum, leftHand, &nCriticalType, &*sFeedbackString);

	lua_pushboolean(L, bHit);
	lua_pushinteger(L, nCriticalType);
	lua_pushstring(L, sFeedbackString->m_pchData);
}

void EEex::GetWeaponHitChance(lua_State* L, CGameSprite* source, CGameSprite* target, CItem* curWeaponIn, int curAttackNum, int leftHand)
{
	EngineVal<CString> sFeedbackString {};

	const int fHitProb = getAttackChance(source, target, curWeaponIn, curAttackNum, leftHand, &*sFeedbackString);

	lua_pushinteger(L, fHitProb);
	lua_pushstring(L, sFeedbackString->m_pchData);
}

bool EEex::IsImmuneToWeapon(CGameSprite* pSprite, CGameSprite* pTarget, byte nWeaponSlot, CItem* pWeapon, int nWeaponAbility)
{
	CWeaponIdentification weaponIdentification;
	pWeapon->LoadWeaponIdentification(&weaponIdentification);

	pSprite->m_derivedStats.m_cSelectiveWeaponTypeList.OverrideWeaponType(
		&pTarget->m_liveTypeAI,
		nWeaponSlot,
		pWeapon->GetItemType(),
		&weaponIdentification
	);

	if (pTarget->GetActiveStats()->m_cImmunitiesWeapon.OnList(&weaponIdentification))
	{
		return true;
	}

	return checkBlockWeaponHit(pSprite, pTarget, pWeapon, pWeapon->GetAbility(nWeaponAbility));
}

void EEex::GetTextWidthHeight(lua_State* L, const char* sText, const char* sFont, int nPointSize, bool bUseFontZoom)
{
	EngineVal<CVidFont> vidFont{};

	const CResRef fontResref { sFont };
	vidFont->SetResRef(&fontResref, true); // This redirects certain fonts based on the current language

	CResFont *const pResFont = vidFont->pRes;

	if (pResFont == nullptr)
	{
		return;
	}

	font_t *const pFont = pResFont->GetFont();

	if (pFont == nullptr)
	{
		return;
	}

	letter_t *const pLetters = *p_g_letters;

	int nWidth = 0x7FFFFFFF;

	if (lua_gettop(L) >= 5 && lua_type(L, 5) != LUA_TNIL)
	{
		const int nUnscaledWidth = tolua_function_tointeger<int>(L, 5, "GetTextWidthHeight");
		nWidth = static_cast<int>(p_DrawTransformToScreenW(static_cast<float>(nUnscaledWidth)));
	}

	int nEffectivePointSize = nPointSize;

	if (bUseFontZoom)
	{
		const int nFontZoom = (*p_g_pBaldurChitin)->m_pObjectGame->m_options.m_graphicsFontZoom;
		nEffectivePointSize = nPointSize * nFontZoom / 100;
	}

	const float fScreenPointSize = p_DrawTransformToScreenH(static_cast<float>(nEffectivePointSize));
	nEffectivePointSize = std::clamp(static_cast<int>(fScreenPointSize), 1, 79);

	// Ignored out parameters
	int nNumLetters;
	int nLastLineHeight;
	adjustmentData_t adjustmentData;

	const int nNumLines = p_wordwrap(
		pLetters,
		0x40000,             // maxletters
		&nNumLetters,
		sText,
		nWidth,
		pFont,
		nEffectivePointSize,
		0,                   // Unused
		0,                   // maxLines
		&nLastLineHeight,
		&adjustmentData,
		false                // indent
	);

	const int nTextWidth = static_cast<int>(ceil(p_DrawTransformFromScreenW(static_cast<float>(pLetters[0].w))));

	//FPrint("Before (Screen): %d, Before (UI): %d, After (Screen): %d, text: \"%s\"\n",
	//	pLetters[0].w,
	//	nTextWidth,
	//	static_cast<int>(p_DrawTransformToScreenW(static_cast<float>(nTextWidth))),
	//	sText);

	lua_pushinteger(L, nTextWidth);

	const line_metric *const pNewLineMetric = &pFont->newLineMetrics[nEffectivePointSize];
	const int nLineHeight = static_cast<int>(ceil(pNewLineMetric->ascent - pNewLineMetric->descent + pNewLineMetric->line_spacing));
	const int nTextHeight = static_cast<int>(ceil(p_DrawTransformFromScreenH(static_cast<float>(nLineHeight * nNumLines))));
	lua_pushinteger(L, nTextHeight);
}

///////////////////////
// START MatchObject //
///////////////////////

__forceinline int operator&(EEex_MatchObjectFlags a, EEex_MatchObjectFlags b)
{
	return static_cast<__int32>(a) & static_cast<__int32>(b);
}

enum class EEex_CheckShortCircuitDirection
{
	BACKWARD = 0,
	FORWARD = 1,
	IMPOSSIBLE = 2,
};

// 3 [ ..., matchFunc, debug, traceback ]
bool EEex_RunMatchFunction(lua_State *const L, CGameObject *const pObject)
{
	lua_pushvalue(L, -3);                                                              // 4 [ ..., matchFunc, debug, traceback, matchFunc ]
	pushGameObjectUD(L, pObject);                                                      // 5 [ ..., matchFunc, debug, traceback, matchFunc, pObject ]
	lua_setglobal(L, "EEex_MatchObject");                                              // 4 [ ..., matchFunc, debug, traceback, matchFunc ]

	if (lua_pcallk(L, 0, 1, -2, 0, nullptr) != LUA_OK)
	{
																					   // 4 [ ..., matchFunc, debug, traceback, error ]
		FPrint("[!][EEex.dll] MatchObject - Runtime error: %s\n", lua_tostring(L, -1));
		lua_pop(L, 1);                                                                 // 3 [ ..., matchFunc, debug, traceback ]
		return false;
	}
																					   // 4 [ ..., matchFunc, debug, traceback, result ]
	const bool toReturn { static_cast<bool>(lua_toboolean(L, -1)) };
	lua_pop(L, 1);                                                                     // 3 [ ..., matchFunc, debug, traceback ]
	return toReturn;
}

bool EEex_CheckMatch(lua_State* L,
	// Loop data
	const EEex_CheckShortCircuitDirection shortCircuitDirection,
	long *const idArray, int *const distanceArray, const short nArray,
	// Area data
	CGameArea& area, const byte *const terrainTable,
	// Checking object
	const long objectID,
	// Caller data
	const CAIObjectType& callerType, const CPoint& callerPos, const CPoint& callerPosAdj,
	// Restrictions
	const bool bNearest, const short range, const int rangeSquared, const bool bCheckLOS,
	const bool bIgnoreNonSprites, const bool bIgnoreInvisible, const bool bIgnoreSleeping, const bool bIgnoreDead)
{
	CGameObject* object;
	if (CGameObjectArray::GetShare(objectID, &object) != 0) {
		return false;
	}

	const CGameObjectType objectType { object->virtual_GetObjectType() };

	if ((bIgnoreNonSprites && objectType != CGameObjectType::SPRITE) || !isAIBase(objectType)) {
		return false;
	}

	const CPoint& objectPos { object->m_pos };
	const CPoint objectPosAdj { objectPos.x, objectPos.y * 4/3 };

	const int yDiff { objectPosAdj.y - callerPosAdj.y };
	const int distanceSquared { square(objectPosAdj.x - callerPosAdj.x) + square(yDiff) };

	if (range != -1)
	{
		// Short-circuit loop based on the sorted nature of m_lVertSort*
		if (shortCircuitDirection == EEex_CheckShortCircuitDirection::BACKWARD)
		{
			if (yDiff < 0)
			{
				if (-yDiff > range) {
					return true;
				}
			}
			else if (yDiff > range) {
				return false;
			}
		}
		else if (shortCircuitDirection == EEex_CheckShortCircuitDirection::FORWARD)
		{
			if (yDiff >= 0)
			{
				if (yDiff > range) {
					return true;
				}
			}
			else if (-yDiff > range) {
				return false;
			}
		}

		if (distanceSquared > rangeSquared) {
			return false;
		}
	}

	if (objectType == CGameObjectType::SPRITE)
	{
		CGameSprite& sprite { *reinterpret_cast<CGameSprite*>(object) };
		CDerivedStats& stats { *sprite.GetActiveStats() };
		const uint generalState { stats.m_generalState };

		if (!sprite.m_active || !sprite.m_activeAI || !sprite.m_activeImprisonment
			|| (bIgnoreInvisible && ((generalState & 0x10) != 0 || stats.m_bSanctuary))
			|| (bIgnoreSleeping && (generalState & 1) != 0)
			|| (bIgnoreDead && (generalState & 0x800) != 0)
			|| !sprite.m_animation.m_animation->virtual_GetAboveGround()
			|| stats.m_cImmunitiesAIType.OnList(&callerType))
		{
			return false;
		}
	}

	if ((bCheckLOS && !area.CheckLOS(&callerPos, &objectPos, terrainTable, 0, range)) ||
		!EEex_RunMatchFunction(L, object))
	{
		return false;
	}

	for (short i { 0 }; i <= nArray; ++i)
	{
		if (bNearest)
		{
			if (distanceSquared >= distanceArray[i]) {
				continue;
			}
		}
		else if (distanceSquared <= distanceArray[i]) {
			continue;
		}

		const short slotsAfter { nArray - i };
		memmove(&idArray[i + 1], &idArray[i], sizeof(long) * slotsAfter);
		memmove(&distanceArray[i + 1], &distanceArray[i], sizeof(int) * slotsAfter);
		idArray[i] = object->m_id;
		distanceArray[i] = distanceSquared;
		return false;
	}

	return false;
}

long EEex::MatchObject(lua_State *const L, CGameObject *const pStartObject, const char *const matchChunk,
	const int nth, int range, const EEex_MatchObjectFlags flags)
{
	STUTTER_LOG_START(long, "EEex::MatchObject")

	if (pStartObject == nullptr || !isAIBase(pStartObject->virtual_GetObjectType())) {
		return -1;
	}

	CGameAIBase *const pStartAIBase { reinterpret_cast<CGameSprite*>(pStartObject) };
	CGameArea *const pArea { pStartAIBase->m_pArea };

	if (pArea == nullptr) {
		return -1;
	}

	const CTypedPtrList<CPtrList,long>::CNode *const pVertListPos { pStartAIBase->virtual_GetVertListPos() };

	if (pVertListPos == nullptr) {
		return -1;
	}

	if (nth < 0 || nth >= MAXBYTE)
	{
		FPrint("[!][EEex.dll] MatchObject - Nth %d invalid, must be [0-255]\n", nth);
		return -1;
	}

	int rangeSquared;
	bool bCheckLOS { (flags & EEex_MatchObjectFlags::IGNORE_LOS) == 0 };

	if (range == 0)
	{
		range = pStartAIBase->virtual_GetVisualRange();
		rangeSquared = square(range);
	}
	else if (range < 0)
	{
		if (range == -1) {
			bCheckLOS = false;
		}
		else
		{
			FPrint("[!][EEex.dll] MatchObject - Range %d invalid, use -1 to ignore\n", range);
			return -1;
		}
	}
	else if (range <= static_cast<int>(sqrt(INT_MAX)))
	{
		if (bCheckLOS)
		{
			if (const short callerVisualRange { pStartAIBase->virtual_GetVisualRange() };
				callerVisualRange < range)
			{
				range = callerVisualRange;
			}
		}
		rangeSquared = square(range);
	}
	else
	{
		FPrint("[!][EEex.dll] MatchObject - Range %d too large, use -1 to ignore\n", range);
		return -1;
	}

	if (luaL_loadstring(L, matchChunk) != LUA_OK)
	{                                                                              // 1 [ ..., error ]
		FPrint("[!][EEex.dll] MatchObject - Compile error: %s\n", lua_tostring(L, -1));
		lua_pop(L, 1);                                                             // 0 [ ... ]
		return -1;
	}
																					// 1 [ ..., matchFunc ]
	lua_getglobal(L, "debug");                                                     // 2 [ ..., matchFunc, debug ]
	lua_getfield(L, -1, "traceback");                                              // 3 [ ..., matchFunc, debug, traceback ]

	const short arraySize { static_cast<short>(nth) + 1 };
	long *const idArray { reinterpret_cast<long*>(alloca(sizeof(long) * arraySize + sizeof(int) * arraySize)) };
	int *const distanceArray { reinterpret_cast<int*>(idArray + arraySize) };

	const int distanceArrayDefault { (flags & EEex_MatchObjectFlags::FARTHEST) == 0
		? INT_MAX
		: INT_MIN };

	for (short i { 0 }; i <= nth; ++i)
	{
		idArray[i] = -1;
		distanceArray[i] = distanceArrayDefault;
	}

	const byte* pTerrainTable { pStartAIBase->virtual_GetTerrainTable() };

	const CAIObjectType& callerType { *pStartAIBase->virtual_GetAIType() };
	const CPoint& callerPos { pStartAIBase->m_pos };
	const CPoint callerPosAdj { callerPos.x, callerPos.y * 4/3 };

	const bool bNearest { (flags & EEex_MatchObjectFlags::FARTHEST) == 0 };
	const bool bIgnoreNonSprites { (flags & EEex_MatchObjectFlags::MATCH_NON_SPRITES) == 0 };
	const bool bIgnoreInvisible {
		(flags & EEex_MatchObjectFlags::IGNORE_INVISIBLE) != 0 ||
		((flags & EEex_MatchObjectFlags::MATCH_INVISIBLE) == 0 && !pStartAIBase->virtual_GetCanSeeInvisible())
	};
	const bool bIgnoreSleeping { (flags & EEex_MatchObjectFlags::MATCH_SLEEPING) == 0 };
	const bool bIgnoreDead { (flags & EEex_MatchObjectFlags::MATCH_DEAD) == 0 };

	#define check(nodeName, stepName, directionName) \
		while (nodeName != nullptr) \
		{ \
			if (EEex_CheckMatch(L, \
				/* Loop data */ \
				directionName, idArray, distanceArray, nth, \
				/* Area data */ \
				*pArea, pTerrainTable, \
				/* Checking object */ \
				nodeName->data, \
				/* Caller data */ \
				callerType, callerPos, callerPosAdj, \
				/* Restrictions */ \
				bNearest, range, rangeSquared, bCheckLOS, \
				bIgnoreNonSprites, bIgnoreInvisible, bIgnoreSleeping, bIgnoreDead)) \
			{ \
				break; \
			} \
			else { \
				nodeName = nodeName->stepName; \
			} \
		}

	if ((flags & EEex_MatchObjectFlags::MATCH_ONLY_BACKLIST) == 0)
	{
		const VertListType vertListType { pStartAIBase->virtual_GetVertListType() };
		if (vertListType == VertListType::LIST_FRONT)
		{
			CTypedPtrList<CPtrList,long>::CNode* pNode { pVertListPos->pPrev };
			check(pNode, pPrev, EEex_CheckShortCircuitDirection::BACKWARD);

			pNode = pVertListPos->pNext;
			check(pNode, pNext, EEex_CheckShortCircuitDirection::FORWARD);
		}
		else
		{
			CTypedPtrList<CPtrList,long>::CNode* pNextNode { pArea->m_lVertSort.m_pNodeHead };
			check(pNextNode, pNext, EEex_CheckShortCircuitDirection::FORWARD);
		}
	}

	long toReturn;

	if ((flags & EEex_MatchObjectFlags::MATCH_DEAD) != 0
		|| (flags & EEex_MatchObjectFlags::MATCH_BACKLIST) != 0
		|| (flags & EEex_MatchObjectFlags::PRIORITIZE_BACKLIST) != 0
		|| (flags & EEex_MatchObjectFlags::MATCH_ONLY_BACKLIST) != 0)
	{
		if ((flags & EEex_MatchObjectFlags::PRIORITIZE_BACKLIST) != 0
			|| (flags & EEex_MatchObjectFlags::MATCH_ONLY_BACKLIST) != 0)
		{
			CTypedPtrList<CPtrList,long>::CNode* pNextNode { pArea->m_lVertSortBack.m_pNodeHead };
			check(pNextNode, pNext, EEex_CheckShortCircuitDirection::IMPOSSIBLE);
			toReturn = idArray[nth];
		}
		else if (toReturn = idArray[nth]; toReturn == -1)
		{
			for (short i { 0 }; i <= nth; ++i)
			{
				idArray[i] = -1;
				distanceArray[i] = distanceArrayDefault;
			}

			CTypedPtrList<CPtrList,long>::CNode* pNextNode { pArea->m_lVertSortBack.m_pNodeHead };
			check(pNextNode, pNext, EEex_CheckShortCircuitDirection::IMPOSSIBLE);
			toReturn = idArray[nth];
		}
	}
	else {
		toReturn = idArray[nth];
	}

	#undef check

	lua_pop(L, 3);                                                                 // 0 [ ... ]
	return toReturn;

	STUTTER_LOG_END
}

/////////////////////
// END MatchObject //
/////////////////////

bool EEex::ShouldEffectBypassOp120(CGameEffect* pEffect) {
	return exEffectInfoMap[pEffect].bypassOp120;
}

int EEex::GetExtendedStatValue(CGameSprite* pSprite, int exStatId) {

	auto& exStatValues = exStatDataMap[pSprite->GetActiveStats()].exStatValues;
	if (auto exStatValuePair = exStatValues.find(exStatId); exStatValuePair != exStatValues.end()) {
		return exStatValuePair->second;
	}

	FPrint("[!][EEex.dll] EEex.GetExtendedStatValue() - Attempted to get invalid extended stat id: %d\n", exStatId);
	return 0;
}

int EEex::GetHighestRefreshRate()
{
	return getHighestRefreshRate();
}

bool EEex::IsPlayerScript(CAIScript* pScript) {
	return exScriptDataMap[pScript].bPlayerScript;
}

// Expects: n     [ ..., t, ... ]
// Returns: n + 1 [ ..., t, ..., tCopy ]
void EEex::DeepCopyIndex(lua_State* L, int tIndex) {

	STUTTER_LOG_START(void, "EEex::DeepCopyIndex")

	// Only deep-copying tables
	if (lua_type(L, tIndex) != LUA_TTABLE) {
		lua_pushvalue(L, tIndex);                 // 1 [ ..., t ]
		return;
	}

	tIndex = lua_absindex(L, tIndex);

	// Push return value (tCopy)
	// and processStack.
	lua_newtable(L);                              // 1 [ ..., tCopy ]
	lua_newtable(L);                              // 2 [ ..., tCopy, processStack ]
	int stackTop = 1;

	// Set initial toFillT (tCopy)
	lua_pushvalue(L, -2);                         // 3 [ ..., tCopy, processStack, tCopy -> toFillT ]
	lua_rawseti(L, -2, stackTop++);               // 2 [ ..., tCopy, processStack ]

	// Set initial toProcessT (t)
	lua_pushvalue(L, tIndex);                     // 3 [ ..., tCopy, processStack, t -> toProcessT ]
	lua_rawseti(L, -2, stackTop++);               // 2 [ ..., tCopy, processStack ]

	// Set initial iterK (nil)
	lua_pushnil(L);                               // 3 [ ..., tCopy, processStack, nil -> iterK ]
	lua_rawseti(L, -2, stackTop++);               // 2 [ ..., tCopy, processStack ]

	while (true) {
	continueOuterWhile:;

		// Read toFillT, toProcessT, and
		// iterK from processStack.
		lua_rawgeti(L, -1, stackTop - 3);         // 3 [ ..., tCopy, processStack, toFillT ]
		lua_rawgeti(L, -2, stackTop - 2);         // 4 [ ..., tCopy, processStack, toFillT, toProcessT ]
		lua_rawgeti(L, -3, stackTop - 1);         // 5 [ ..., tCopy, processStack, toFillT, toProcessT, iterK ]

		while (lua_next(L, -2)) {
													// 6 [ ..., tCopy, processStack, toFillT, toProcessT, k, v ]
			if (lua_type(L, -1) == LUA_TTABLE) {

				// Save iterK to resume later
				lua_pushvalue(L, -2);             // 7 [ ..., tCopy, processStack, toFillT, toProcessT, k, v, k ]
				lua_rawseti(L, -6, stackTop - 1); // 6 [ ..., tCopy, processStack, toFillT, toProcessT, k, v ]

				// Set next toFillT ({})
				lua_newtable(L);                  // 7 [ ..., tCopy, processStack, toFillT, toProcessT, k, v, nextToFillT ]
				lua_rawseti(L, -6, stackTop++);   // 6 [ ..., tCopy, processStack, toFillT, toProcessT, k, v ]

				// Set next toProcessT (v)
				lua_pushvalue(L, -1);             // 7 [ ..., tCopy, processStack, toFillT, toProcessT, k, v, nextToProcessT ]
				lua_rawseti(L, -6, stackTop++);   // 6 [ ..., tCopy, processStack, toFillT, toProcessT, k, v ]

				// Set next iterK (nil)
				lua_pushnil(L);                   // 7 [ ..., tCopy, processStack, toFillT, toProcessT, k, v, nil -> nextIterK ]
				lua_rawseti(L, -6, stackTop++);   // 6 [ ..., tCopy, processStack, toFillT, toProcessT, k, v ]

				// Jump to process subtable
				lua_pop(L, 4);                    // 2 [ ..., tCopy, processStack ]
				goto continueOuterWhile;
			}
			else {
				// toFillT[iterK] = v
				lua_pushvalue(L, -2);             // 7 [ ..., tCopy, processStack, toFillT, toProcessT, k, v, k ]
				lua_insert(L, -2);                // 7 [ ..., tCopy, processStack, toFillT, toProcessT, k, k, v ]
				lua_rawset(L, -5);                // 5 [ ..., tCopy, processStack, toFillT, toProcessT, k ]
			}
		}
													// 4 [ ..., tCopy, processStack, toFillT, toProcessT ]
		if (stackTop == 4) {
			// The top-level table doesn't have
			// a parent to store its value on,
			// deep copy done.
			lua_pop(L, 3);                        // 1 [ ..., tCopy ]
			return;
		}

		// Remove toFillT, toProcessT, and
		// iterK from processStack.
		lua_pushnil(L);                           // 5 [ ..., tCopy, processStack, toFillT, toProcessT, nil ]
		lua_rawseti(L, -4, --stackTop);           // 4 [ ..., tCopy, processStack, toFillT, toProcessT ]
		lua_pushnil(L);                           // 5 [ ..., tCopy, processStack, toFillT, toProcessT, nil ]
		lua_rawseti(L, -4, --stackTop);           // 4 [ ..., tCopy, processStack, toFillT, toProcessT ]
		lua_pushnil(L);                           // 5 [ ..., tCopy, processStack, toFillT, toProcessT, nil ]
		lua_rawseti(L, -4, --stackTop);           // 4 [ ..., tCopy, processStack, toFillT, toProcessT ]

		// parentToFillT[parentIterK] = toFillT
		lua_rawgeti(L, -3, stackTop - 3);         // 5 [ ..., tCopy, processStack, toFillT, toProcessT, parentToFillT ]
		lua_rawgeti(L, -4, stackTop - 1);         // 6 [ ..., tCopy, processStack, toFillT, toProcessT, parentToFillT, parentIterK ]
		lua_pushvalue(L, -4);                     // 7 [ ..., tCopy, processStack, toFillT, toProcessT, parentToFillT, parentIterK, toFillT ]
		lua_rawset(L, -3);                        // 5 [ ..., tCopy, processStack, toFillT, toProcessT, parentToFillT ]

		// Continue parent processing
		lua_pop(L, 3);                            // 2 [ ..., tCopy, processStack ]
	}

	STUTTER_LOG_END
}

void EEex::DeepCopy(lua_State* L) {
	EEex::DeepCopyIndex(L, 1);
	return;
}

bool EEex::IsDefaultAttackCursor() {

	CInfGame *const pGame = (*p_g_pBaldurChitin)->m_pObjectGame;
	CGameArea *const pArea = pGame->m_gameAreas[pGame->m_visibleArea];

	if (pArea == nullptr) {
		return false;
	}

	CGameObject* pObject;
	if (CGameObjectArray::GetShare(pArea->m_iPicked, &pObject) || pObject->m_objectType != CGameObjectType::SPRITE) {
		return false;
	}

	CGameSprite *const pSprite = reinterpret_cast<CGameSprite*>(pObject);

	return
	(
		pGame->m_nState == 0
		&&
		pGame->m_group.m_memberList.m_nCount != 0
		&&
		(
			(
				pGame->GetCharacterPortraitNum(pSprite->m_id) == -1
				&&
				!pGame->m_allies.Find(pSprite->m_id, nullptr)
				&&
				!pGame->m_familiars.Find(pSprite->m_id, nullptr)
				&&
				(
					pSprite->GetActiveStats()->m_nPuppetMasterId == -1
					||
					pSprite->m_typeAI.m_EnemyAlly > 15 // EA_CONTROLCUTOFF
				)
			)
			||
			(
				pGame->m_gameSave.m_bArenaMode
				&&
				!pSprite->InControl()
			)
		)
		&&
		(
			pSprite->m_typeAI.m_EnemyAlly >= 200 // EA_EVILCUTOFF
			||
			pSprite->m_typeAI.m_EnemyAlly == 28 // EA_GOODBUTRED
		)
	);
}

void EEex::DestroyAllTemplates(lua_State* L, const char* menuName) {

	uiMenu *const pMenu = p_findMenu(menuName, 0, 0);

	if (pMenu == nullptr) {
		return;
	}

	uiItem** pPrevItemNext = &pMenu->items;

	for (uiItem* pCurItem = pMenu->items; pCurItem != nullptr; pCurItem = pCurItem->next) {

		if (pCurItem->templateName == nullptr) {
			pPrevItemNext = &pCurItem->next;
			continue;
		}

		*pPrevItemNext = pCurItem->next;
		EEex::Menu_Hook_FreeUITemplate(pCurItem);
	}
}

void EEex::ForceScrollbarRenderForItemName(lua_State *const L) {

	const char *const pItemName = tolua_function_tostring(L, 1, "ForceScrollbarRenderForItemName");
	const int type = lua_type(L, 2);

	if (type == LUA_TBOOLEAN) {
		exForceScrollbarRenderForItemName[pItemName] = tolua_function_toboolean(L, 2, "ForceScrollbarRenderForItemName");
	}
	else if (type == LUA_TNIL) {
		exForceScrollbarRenderForItemName.erase(pItemName);
	}
	else {
		luaL_error(L, "invalid type '%s' for argument #2 in function 'ForceScrollbarRenderForItemName'; 'boolean' or 'nil' expected.", tolua_typename(L, 2));
	}
}

const char* EEex::FormatPointerAsEngine(uintptr_t ptr) {
	return p_va("%p", ptr);
}

static void addItemToMenu(uiMenu* pMenu, uiItem* pItem) {

	uiItem* pLastNode = pMenu->items;

	if (pLastNode == nullptr) {
		pMenu->items = pItem;
	}
	else {
		while (pLastNode->next != nullptr) pLastNode = pLastNode->next;
		pLastNode->next = pItem;
	}

	pItem->menu = pMenu;
}

static uiItem* createBlankUIItem() {

	uiItem *const pNewItem = reinterpret_cast<uiItem*>(p_malloc(sizeof(uiItem)));
	memset(pNewItem, 0, sizeof(uiItem));

	pNewItem->list.showHighlight = 1;
	pNewItem->edit.cursor = -1;

	return pNewItem;
}

static uiItem* copyUIItem(const uiItem *const pToCopy) {
	uiItem *const pCopy = reinterpret_cast<uiItem*>(p_malloc(sizeof(uiItem)));
	*pCopy = *pToCopy;
	return pCopy;
}

static uiItem* createTemplateFromCopy(lua_State* L, const char* menuName, const char* templateName, uiItem* pItem) {

	uiMenu *const pMenu = p_findMenu(menuName, 0, 0);

	if (pMenu == nullptr) {
		return nullptr;
	}

	uiItem *const pTemplate = copyUIItem(pItem);
	pTemplate->next = nullptr;

	uiItem *const pTemplateHolder = createBlankUIItem();

	const std::string& storedTemplateName = *exTemplateNames.emplace(templateName).first;
	pTemplateHolder->type = uiItemType::ITEM_TEMPLATE;
	pTemplateHolder->name = storedTemplateName.c_str();
	pTemplateHolder->uiTemplate.item = pTemplate;

	addItemToMenu(pMenu, pTemplateHolder);

	lua_getglobal(L, "nameToItem");            // 1 [ ..., nameToItem ]
	lua_pushstring(L, templateName);           // 2 [ ..., nameToItem, templateName ]
	lua_pushlightuserdata(L, pTemplateHolder); // 3 [ ..., nameToItem, templateName, pTemplateHolder ]
	lua_settable(L, -3);                       // 1 [ ..., nameToItem ]
	lua_pop(L, 1);                             // 0 [ ... ]

	return pTemplate;
}

static uiItem* uiCreateFromTemplate(
	lua_State* L, const char* menuName, const char* templateName, int instanceId, int x, int y, std::optional<int> w, std::optional<int> h)
{
	uiMenu *const pMenu = p_findMenu(menuName, 0, 0);

	if (pMenu == nullptr) {
		return nullptr;
	}

	lua_getglobal(L, "nameToItem");  // 1 [ ..., nameToItem ]
	lua_pushstring(L, templateName); // 2 [ ..., nameToItem, sTemplate ]
	lua_gettable(L, -2);             // 2 [ ..., nameToItem, nameToItem[sTemplate] ]
	uiItem *const pTemplateItem = reinterpret_cast<uiItem*>(lua_touserdata(L, -1));
	lua_pop(L, 2);

	if (pTemplateItem == nullptr) {
		return nullptr;
	}

	uiItem *const pNewItem = copyUIItem(pTemplateItem->uiTemplate.item);
	pNewItem->instanceId = instanceId;
	pNewItem->templateName = pTemplateItem->name;
	pNewItem->area.x = x;
	pNewItem->area.y = y;

	if (w.has_value()) {
		pNewItem->area.w = *w;
	}

	if (h.has_value()) {
		pNewItem->area.h = *h;
	}

	addItemToMenu(pMenu, pNewItem);
	return pNewItem;
}

uiItem* EEex::CreateTemplateFromCopy(lua_State* L, const char* menuName, const char* templateName, uiItem* pItem) {
	return createTemplateFromCopy(L, menuName, templateName, pItem);
}

// 7 [ menuName, templateName, instanceId, x, y, w, h ]
uiItem* EEex::InjectTemplateInstance(lua_State* L, const char* menuName, const char* templateName, int instanceId, int x, int y) {
	const std::optional<int> w = getOptionalInt<int>(L, 6, "InjectTemplateInstance");
	const std::optional<int> h = getOptionalInt<int>(L, 7, "InjectTemplateInstance");
	return uiCreateFromTemplate(L, menuName, templateName, instanceId, x, y, w, h);
}

void EEex::GetINIString(
	lua_State *const L,
	const char *const iniPath,
	const char *const section,
	const char *const key,
	const char *const def
)
{
	String result{};

	const DWORD lastError = GetINIStrDef(
		sharedState().WorkingFolder() + NulTermStrToStr(iniPath),
		NulTermStrToStr(section).c_str(),
		NulTermStrToStr(key).c_str(),
		NulTermStrToStr(def).c_str(),
		result
	);

	if (lastError != ERROR_SUCCESS)
	{
		FPrint("[EEex.dll] EEex::GetINIString() - GetINIStrDef() failed (%d)", lastError);
		lua_pushstring(L, def);
		return;
	}

	lua_pushstring(L, StrToStrA(result).c_str());
}

void EEex::SetINIString(
	const char *const iniPath,
	const char *const section,
	const char *const key,
	const char *const value
)
{
	const DWORD lastError = SetINIStr(
		sharedState().WorkingFolder() + NulTermStrToStr(iniPath),
		NulTermStrToStr(section).c_str(),
		NulTermStrToStr(key).c_str(),
		NulTermStrToStr(value).c_str()
	);

	if (lastError != ERROR_SUCCESS)
	{
		FPrint("[EEex.dll] EnhancedWidescreen::SetINIString() - SetINIStr() failed (%d)", lastError);
	}
}

void EEex::SetUIItemExtraScrollbarPad(uiItem* pItem, int nExtraPad) {
	exUIItemData[pItem].nExtraScrollbarPad = nExtraPad;
}

void EEex::SetUIItemScrollbarPadCollapses(uiItem* pItem, bool bCollapseScrollbarPadWhenHidden) {
	exUIItemData[pItem].bCollapseScrollbarPadWhenHidden = bCollapseScrollbarPadWhenHidden;
}

/////////////////////////////////
//          Overrides          //
/////////////////////////////////

int CAICondition::Override_Hold(CTypedPtrList<CPtrList, CAITrigger*>* pTriggerList, CGameAIBase* pCaller)
{
	auto pNode = this->m_triggerList.m_pNodeHead;
	if (pNode == nullptr) {
		return 1;
	}

	bool bRet = false;
	int nORCounter = 0;

	bool bNextTriggerObject = false;
	CGameAIBase* pNextTriggerObject = nullptr;

	// EEex
	int nTrigger = 0;

	do
	{
		if (nORCounter <= 0) {
			bRet = false;
		}

		CAITrigger *const pTrigger = pNode->data;
		const short nTriggerID = pTrigger->m_triggerID;

		if (nTriggerID == 0x4089) // OR
		{
			nORCounter = pTrigger->m_specificID;
		}
		else if (nTriggerID == 0x40E0) // NextTriggerObject
		{
			EngineVal<CAIObjectType> nextTriggerObjectType{ &pTrigger->m_triggerCause };
			nextTriggerObjectType->Decode(pCaller);

			bNextTriggerObject = true;
			pNextTriggerObject = reinterpret_cast<CGameAIBase*>(nextTriggerObjectType->GetShareType(pCaller, CGameObjectType::AIBASE, 0));

			if (pNextTriggerObject != nullptr && nORCounter < 1) {
				bRet = true;
			}
		}
		else {
			--nORCounter;
		}

		if (nTriggerID != 0x40E0) // NOT NextTriggerObject
		{
			if (bNextTriggerObject)
			{
				if (pNextTriggerObject != nullptr)
				{
					// EEex
					if (EEex::bInTrackedResponse)
					{
						for (auto callback : triggerHitCallbacks) {
							callback(nTrigger);
						}
					}

					bNextTriggerObject = false;
					const bool bTriggerHolds = this->TriggerHolds(pTrigger, pTriggerList, pNextTriggerObject);
					bRet |= bTriggerHolds;

					// EEex
					if (EEex::bInTrackedResponse)
					{
						for (auto callback : triggerEvaluatedCallbacks) {
							callback(bTriggerHolds);
						}
					}
				}
			}
			else
			{
				// EEex
				if (EEex::bInTrackedResponse)
				{
					for (auto callback : triggerHitCallbacks) {
						callback(nTrigger);
					}
				}

				const bool bTriggerHolds = this->TriggerHolds(pTrigger, pTriggerList, pCaller);
				bRet |= bTriggerHolds;

				// EEex
				if (EEex::bInTrackedResponse)
				{
					for (auto callback : triggerEvaluatedCallbacks) {
						callback(bTriggerHolds);
					}
				}
			}
		}

		if (!bRet && nORCounter < 1) // Fail
		{
			break;
		}

		pNode = pNode->pNext;

		// EEex
		++nTrigger;
	}
	while (pNode != nullptr);

	return bRet;
}

int CAICondition::Override_TriggerHolds(CAITrigger* pTrigger, CTypedPtrList<CPtrList, CAITrigger*>* pTriggerList, CGameAIBase* pCaller)
{
	bool nRet = false;

	if ((pTrigger->m_triggerID & 0x4000) == 0) // Event-driven trigger
	{
		for (auto pNode = pTriggerList->m_pNodeHead; pNode != nullptr; pNode = pNode->pNext)
		{
			pTrigger->m_triggerCause.Decode(pCaller);
			nRet = pNode->data->OfType(pTrigger);

			if ((pTrigger->m_flags & 1) != 0) // Inverted
			{
				nRet = !nRet;
			}

			if (nRet) {
				break;
			}
		}
	}
	else // Status trigger
	{
		nRet = pCaller->virtual_EvaluateStatusTrigger(pTrigger);

		if ((pTrigger->m_flags & 1) != 0) // Inverted
		{
			nRet = !nRet;
		}
	}

	return nRet;
}

void CChitin::Override_SynchronousUpdate() {

	CWarp *const pActiveEngine = this->pActiveEngine;

	if (!this->bEngineActive || pActiveEngine == nullptr) {
		return;
	}

	CProgressBar *const pProgressBar = &this->cProgressBar;

	if (pProgressBar->m_bProgressBarActivated == 1) {

		if (pProgressBar->m_nActionProgress != 0 || pProgressBar->m_nActionTarget != 0) {

			this->virtual_SetProgressBar(
				1,
				pProgressBar->m_nProgressBarCaption,
				pProgressBar->m_nActionProgress,
				pProgressBar->m_nActionTarget,
				pProgressBar->m_bTravelActive,
				pProgressBar->m_nParchmentCaption,
				pProgressBar->m_bWaiting,
				pProgressBar->m_nWaitingReason,
				this->cNetwork.m_bConnectionEstablished == 1 && !pProgressBar->m_bDisableMinibars && pProgressBar->m_nActionProgress == pProgressBar->m_nActionTarget,
				pProgressBar->m_bTimeoutVisible,
				pProgressBar->m_nSecondsToTimeout
			);
		}
	}
	else {

		++this->m_nRenderElasped;
		const uint nTicks = p_SDL_GetTicks();

		if (nTicks - this->m_nRenderTickCount > 1000) {
			this->m_nRenderPerSec = this->m_nRenderElasped;
			this->m_nRenderElasped = 0;
			this->m_nRenderTickCount = nTicks;
		}

		// Patch: Fix scrollbar visibility change causing an incomplete content wrapping state to be presented for 1 frame
		do {
			if (!this->m_bManualFrameControl) {
				p_DrawClear();
			}

			pActiveEngine->virtual_ResetControls();
			pActiveEngine->virtual_TimerSynchronousUpdate();

			exNeedRenderRepass = false;
			pActiveEngine->virtual_RenderUI();
		}
		while (exNeedRenderRepass);

		// Patch: Uncap fps code controls back buffer flips; a frame might need to be rendered more than once before being flipped
		// |
		// | if (!this->m_bManualFrameControl) {
		// |     this->cVideo.pCurrentMode->Flip(1);
		// | }
		// |
	}
}

void updateScriptingObject(CGameAIBase* pAIBase, EEex_ScriptingObject scriptingObject, CAIObjectType* pToSet, CAIObjectType* pToSetWith) {

	if (*pToSet != pToSetWith) {

		pToSet->Set(pToSetWith);

		lua_State *const L = *p_g_lua;
		luaCallProtected(L, 2, 0, [&](int _) {
			lua_getglobal(L, "EEex_AIBase_LuaHook_OnScriptingObjectUpdated"); // 1 [ ..., EEex_AIBase_LuaHook_OnScriptingObjectUpdated ]
			tolua_pushusertype(L, pAIBase, "CGameAIBase");                    // 2 [ ..., EEex_AIBase_LuaHook_OnScriptingObjectUpdated, pAIBaseUD ]
			lua_pushinteger(L, static_cast<__int32>(scriptingObject));        // 3 [ ..., EEex_AIBase_LuaHook_OnScriptingObjectUpdated, pAIBaseUD, scriptingObject ]
		});
	}
}

void CGameAIBase::Override_ApplyTriggers() {

	CBaldurChitin *const pBaldurChitin = *p_g_pBaldurChitin;
	CInfGame *const pGame = pBaldurChitin->m_pObjectGame;

	if (pGame->m_worldTime.m_gameTime % 3600 == 0) {
		CMessageUpdateReaction *const pMessage = newEngineObj<CMessageUpdateReaction>(11, this->m_id, this->m_id);
		pBaldurChitin->m_cMessageHandler.AddMessage(pMessage, 0);
	}

	if (this->virtual_GetObjectType() == CGameObjectType::SPRITE) {
		CGameSprite *const pSprite = reinterpret_cast<CGameSprite*>(this);
		pSprite->GetActiveStats()->m_cContingencyList.Process(pSprite);
	}

	for (auto pNode = this->m_pendingTriggers.m_pNodeHead; pNode != nullptr; pNode = pNode->pNext) {

		CAITrigger *const pTrigger = pNode->data;
		if ((pTrigger->m_flags & 4) != 0) {
			continue;
		}
		pTrigger->m_flags |= 4;

		switch (pTrigger->m_triggerID) {

			case 0x0002: { // AttackedBy

				this->virtual_AutoPause(2);
				this->m_lAttackStyle = pTrigger->m_specificID;

				if
				(
					pGame->GetCharacterPortraitNum(this->m_id) == -1
					||
					pGame->GetCharacterPortraitNum(pTrigger->m_triggerCause.m_Instance) == -1
				)
				{
					updateScriptingObject(this, EEex_ScriptingObject::ATTACKER, &this->m_lAttacker, &pTrigger->m_triggerCause);
				}
				break;
			}
			case 0x0003: { // Help
				updateScriptingObject(this, EEex_ScriptingObject::HELP, &this->m_lHelp, &pTrigger->m_triggerCause);
				break;
			}
			case 0x0006: { // ReceivedOrder
				updateScriptingObject(this, EEex_ScriptingObject::ORDERED_BY, &this->m_lOrderedBy, &pTrigger->m_triggerCause);
				break;
			}
			case 0x0007: { // Said
				updateScriptingObject(this, EEex_ScriptingObject::TALKED_TO, &this->m_lTalkedTo, &pTrigger->m_triggerCause);
				break;
			}
			case 0x0020: { // HitBy

				this->virtual_AutoPause(4);
				this->m_lAttackStyle = pTrigger->m_specificID;

				updateScriptingObject(this, EEex_ScriptingObject::HITTER, &this->m_lHitter, &pTrigger->m_triggerCause);
				break;
			}
			case 0x002F: { // Heard
				updateScriptingObject(this, EEex_ScriptingObject::HEARD, &this->m_lHeard, &pTrigger->m_triggerCause);
				break;
			}
			case 0x0097: { // Summoned
				updateScriptingObject(this, EEex_ScriptingObject::SUMMONED_BY, &this->m_lSummonedBy, &pTrigger->m_triggerCause);
				break;
			}
		}

		if (pGame->SAVE_OBJECT_LIST.Find(pTrigger->m_triggerID) != nullptr) {
			updateScriptingObject(this, EEex_ScriptingObject::TRIGGER, &this->m_lTrigger, &pTrigger->m_triggerCause);
		}

		if (this->virtual_GetObjectType() == CGameObjectType::SPRITE) {
			CGameSprite *const pSprite = reinterpret_cast<CGameSprite*>(this);
			pSprite->GetActiveStats()->m_cContingencyList.ProcessTrigger(pSprite, pTrigger);
		}
	}
}

static void onEventTriggerSet(CGameAIBase *const pAIBase, CAITrigger *const pTrigger) {

	if (!EEex::AIBase_LuaHook_OnEventTriggerSet_Enabled) {
		return;
	}

	lua_State *const L = *p_g_lua;
	luaCallProtected(L, 2, 0, [&](int) {
		lua_getglobal(L, "EEex_AIBase_LuaHook_OnEventTriggerSet"); // 1 [ ..., EEex_AIBase_LuaHook_OnEventTriggerSet ]
		pushGameObjectUD(L, pAIBase);                              // 2 [ ..., EEex_AIBase_LuaHook_OnEventTriggerSet, pAIBaseUD ]
		tolua_pushusertype(L, pTrigger, "CAITrigger");             // 3 [ ..., EEex_AIBase_LuaHook_OnEventTriggerSet, pAIBaseUD, pTriggerUD ]
	});
}

void CGameAIBase::Override_SetTrigger(const CAITrigger* pTrigger) {

	CAITrigger *const pTriggerCopy = newEngineObj<CAITrigger>(pTrigger);

	onEventTriggerSet(this, pTriggerCopy);
	this->m_pendingTriggers.AddTail(pTriggerCopy);
	this->m_bNewTrigger = 1;

	if ((pTriggerCopy->m_flags & 4) != 0) {
		return;
	}
	pTriggerCopy->m_flags |= 4;

	CInfGame *const pGame = (*p_g_pBaldurChitin)->m_pObjectGame;

	switch (pTriggerCopy->m_triggerID) {

		case 0x0002: { // AttackedBy

			this->virtual_AutoPause(2);

			CGameSprite* pSprite = reinterpret_cast<CGameSprite*>(pTriggerCopy->m_triggerCause.GetShareType(this, CGameObjectType::SPRITE, 0));
			if (pSprite != nullptr) {
				// I don't know why the engine repeats this
				pSprite = reinterpret_cast<CGameSprite*>(pTriggerCopy->m_triggerCause.GetShareType(this, CGameObjectType::SPRITE, 0));
				if ((pSprite->GetActiveStats()->m_generalState & 0x800) != 0) {
					break;
				}
			}

			this->m_lAttackStyle = pTriggerCopy->m_specificID;
			if
			(
				pGame->GetCharacterPortraitNum(this->m_id) == -1
				||
				pGame->GetCharacterPortraitNum(pTriggerCopy->m_triggerCause.m_Instance) == -1
			)
			{
				updateScriptingObject(this, EEex_ScriptingObject::ATTACKER, &this->m_lAttacker, &pTriggerCopy->m_triggerCause);
			}
			break;
		}
		case 0x0003: { // Help
			updateScriptingObject(this, EEex_ScriptingObject::HELP, &this->m_lHelp, &pTriggerCopy->m_triggerCause);
			break;
		}
		case 0x0006: { // ReceivedOrder
			updateScriptingObject(this, EEex_ScriptingObject::ORDERED_BY, &this->m_lOrderedBy, &pTriggerCopy->m_triggerCause);
			break;
		}
		case 0x0007: { // Said
			updateScriptingObject(this, EEex_ScriptingObject::TALKED_TO, &this->m_lTalkedTo, &pTriggerCopy->m_triggerCause);
			break;
		}
		case 0x0020: { // HitBy

			this->virtual_AutoPause(4);
			this->m_lAttackStyle = pTriggerCopy->m_specificID;

			updateScriptingObject(this, EEex_ScriptingObject::HITTER, &this->m_lHitter, &pTriggerCopy->m_triggerCause);
			break;
		}
		case 0x002F: { // Heard
			updateScriptingObject(this, EEex_ScriptingObject::HEARD, &this->m_lHeard, &pTriggerCopy->m_triggerCause);
			break;
		}
		case 0x004C: { // Entered
			if (this->virtual_GetObjectType() == CGameObjectType::TRIGGER) {
				CGameTrigger *const pTrigger = reinterpret_cast<CGameTrigger*>(this);
				if ((pTrigger->m_dwFlags & 2) == 0) {
					pTrigger->SetDrawPoly(0);
				}
			}
			break;
		}
		case 0x0052: { // Opened
			if (this->virtual_GetObjectType() == CGameObjectType::DOOR) {
				CGameDoor *const pDoor = reinterpret_cast<CGameDoor*>(this);
				if ((pDoor->m_dwFlags & 4) == 0) {
					pDoor->SetDrawPoly(0);
				}
			}
			else {
				if (this->virtual_GetObjectType() == CGameObjectType::CONTAINER) {
					CGameContainer *const pContainer = reinterpret_cast<CGameContainer*>(this);
					if ((pContainer->m_dwFlags & 8) == 0) {
						pContainer->SetDrawPoly(0);
					}
				}
			}
			break;
		}
		case 0x0097: { // Summoned
			updateScriptingObject(this, EEex_ScriptingObject::SUMMONED_BY, &this->m_lSummonedBy, &pTriggerCopy->m_triggerCause);
			break;
		}
	}

	if (pGame->SAVE_OBJECT_LIST.Find(pTriggerCopy->m_triggerID) != nullptr) {
		updateScriptingObject(this, EEex_ScriptingObject::TRIGGER, &this->m_lTrigger, &pTriggerCopy->m_triggerCause);
	}

	if (this->virtual_GetObjectType() == CGameObjectType::SPRITE) {
		CGameSprite *const pSprite = reinterpret_cast<CGameSprite*>(this);
		pSprite->GetActiveStats()->m_cContingencyList.ProcessTrigger(pSprite, pTriggerCopy);
	}
}

void CMessageSetLastObject::Override_Run() {

	CGameObject* pObject;
	if
	(
		CGameObjectArray::GetShare(this->m_targetId, &pObject) != 0
		||
		(pObject->virtual_GetObjectType() & CGameObjectType::AIBASE) == 0
	)
	{
		return;
	}

	if (pObject->virtual_GetObjectType() == CGameObjectType::SPRITE) {
		CGameSprite *const pSprite = reinterpret_cast<CGameSprite*>(pObject);
		if ((pSprite->m_derivedStats.m_generalState & 0x80) != 0 || (pSprite->m_baseStats.m_generalState & 0x80) != 0) {
			// STONE_DEATH
			return;
		}
	}

	CGameAIBase *const pAIBase = reinterpret_cast<CGameAIBase*>(pObject);

	switch (this->m_type) {
		case 0x0002: { // AttackedBy
			updateScriptingObject(pAIBase, EEex_ScriptingObject::ATTACKER, &pAIBase->m_lAttacker, &this->m_lAttacker);
			pAIBase->m_lAttackerSent.Set(&this->m_lAttacker);
			break;
		}
		case 0x0003: { // Help
			updateScriptingObject(pAIBase, EEex_ScriptingObject::HELP, &pAIBase->m_lHelp, &this->m_lAttacker);
			pAIBase->m_lHelpSent.Set(&this->m_lAttacker);
			break;
		}
		case 0x0006: { // ReceivedOrder
			updateScriptingObject(pAIBase, EEex_ScriptingObject::ORDERED_BY, &pAIBase->m_lOrderedBy, &this->m_lAttacker);
			pAIBase->m_lOrderedBySent.Set(&this->m_lAttacker);
			break;
		}
		case 0x0007: { // Said
			updateScriptingObject(pAIBase, EEex_ScriptingObject::TALKED_TO, &pAIBase->m_lTalkedTo, &this->m_lAttacker);
			pAIBase->m_lTalkedToSent.Set(&this->m_lAttacker);
			break;
		}
		case 0x0020: { // HitBy
			updateScriptingObject(pAIBase, EEex_ScriptingObject::HITTER, &pAIBase->m_lHitter, &this->m_lAttacker);
			pAIBase->m_lHitterSent.Set(&this->m_lAttacker);
			break;
		}
		case 0x002F: { // Heard
			updateScriptingObject(pAIBase, EEex_ScriptingObject::HEARD, &pAIBase->m_lHeard, &this->m_lAttacker);
			pAIBase->m_lHeardSent.Set(&this->m_lAttacker);
			break;
		}
		case 0x004B: { // Killed
			updateScriptingObject(pAIBase, EEex_ScriptingObject::KILLED, &pAIBase->m_lKilled, &this->m_lAttacker);
			pAIBase->m_lKilledSent.Set(&this->m_lAttacker);
			break;
		}
		case 0x0097: { // Summoned
			updateScriptingObject(pAIBase, EEex_ScriptingObject::SUMMONED_BY, &pAIBase->m_lSummonedBy, &this->m_lAttacker);
			pAIBase->m_lSummonedBySent.Set(&this->m_lAttacker);
			break;
		}
		case 0x401C: { // See
			updateScriptingObject(pAIBase, EEex_ScriptingObject::SEEN, &pAIBase->m_lSeen, &this->m_lAttacker);
			pAIBase->m_lSeenSent.Set(&this->m_lAttacker);
			break;
		}
		default: {
			updateScriptingObject(pAIBase, EEex_ScriptingObject::TRIGGER, &pAIBase->m_lTrigger, &this->m_lAttacker);
			pAIBase->m_lTriggerSent.Set(&this->m_lAttacker);
			break;
		}
	}
}

void CScreenMap::Override_OnLButtonDblClk(CPoint cPoint) {

	CBaldurEngine *const pActiveEngine = reinterpret_cast<CBaldurEngine*>((*p_g_pBaldurChitin)->pActiveEngine);
	pActiveEngine->OnLeftPanelButtonClick(0);

	// Vanilla Bugfix: Fix closing the local area map with a double click resulting in the world screen responding to the button up event
	// |
	lua_State *const L = luaState();
	luaCallProtected(L, 0, 0, [&](int _) {
		lua_getglobal(L, "EEex_Fix_LuaHook_OnLocalMapDoubleClick");
	});
}

void EEex::Override_bootstrapLua() {

	//*p_g_lua = luaL_newstate();
	lua_State *const L = luaState();
	*p_g_lua = L;

	//luaL_requiref(L, "_G", luaopen_base, 1);
	//lua_settop(L, -2);

	lua_pushcfunction(L, p_l_log_print);
	lua_setglobal(L, "print");

	//luaL_requiref(L, "table", luaopen_table, 1);
	//lua_settop(L, -2);

	//luaL_requiref(L, "string", luaopen_string, 1);
	//lua_settop(L, -2);

	//luaL_requiref(L, "bit32", luaopen_bit32, 1);
	//lua_settop(L, -2);

	//luaL_requiref(L, "math", luaopen_math, 1);
	//lua_settop(L, -2);

	//luaL_requiref(L, "debug", luaopen_debug, 1);
	//lua_settop(L, -2);

	lua_atpanic(L, p_panic);

	int result = luaL_loadstring(L,
R"(
options = {};
function SetPrivateProfileString( section, key, value )
	if options[ section ] == nil then options[ section ] = {} end
	options[ section ][ key ] = value;
end
)"
	);

	if (result == 0) {
		lua_pcallk(L, 0, -1, 0, 0, nullptr);
	}

	lua_pushcfunction(L, p_Chitin_GetSectionCallback);
	lua_setglobal(L, "Chitin_GetSectionCallback");

	result = luaL_loadstring(L,
R"(
function getOptionsSection(sectionName, functionPointer, batton)
	for index,value in pairs(options) do
		if(index == sectionName) then
			for index2,value2 in pairs(value) do
				Chitin_GetSectionCallback(functionPointer, index2, value2, batton)
			end
		end
	end
end
)"
	);

	if (result == 0) {
		lua_pcallk(L, 0, -1, 0, 0, nullptr);
	}

	result = luaL_loadstring(L,
R"(
languages = {}
function setLanguageVisible( locale )
	languages[locale] = {0, 0, locale}
end
)"
	);

	if (result == 0) {
		lua_pcallk(L, 0, -1, 0, 0, nullptr);
	}
}

int checkNoSavingThrowsAndEvasion(CGameEffect *const pEffect, CGameSprite *const pTarget) {

	if ((pEffect->m_savingThrow & 0x1F) == 0) {

		// .EFF [+0x5C] BIT2
		// Automatically set by:
		//   Targeting modes 3, 4, 5, 6, 7, and 8
		//   Secondary AoE projectiles

		if ((pEffect->m_flags & 4) != 0) {

			for (auto pNode = pTarget->m_equipedEffectList.m_pNodeHead; pNode != nullptr; pNode = pNode->pNext) {
				// CGameEffectEvadeAreaOfEffect
				if (pNode->data->m_effectId == 0x142) {
					pEffect->m_savingThrow >>= 5;
					goto checkStillNoSavingThrow;
				}
			}

			for (auto pNode = pTarget->m_timedEffectList.m_pNodeHead; pNode != nullptr; pNode = pNode->pNext) {
				// CGameEffectEvadeAreaOfEffect
				if (pNode->data->m_effectId == 0x142) {
					pEffect->m_savingThrow >>= 5;
				}
			}
		}

	checkStillNoSavingThrow:;
		if ((pEffect->m_savingThrow & 0x1F) == 0) {
			return true; // No saving throws defined or evaded
		}
	}

	return false; // Not evaded
}

int EEex::Override_CGameEffect_CheckSave(CGameEffect *const pEffect, CGameSprite *const pTarget,
	byte *const saveVSDeathRollRaw, byte *const saveVSWandsRollRaw, byte *const saveVSPolyRollRaw,
	byte *const saveVSBreathRollRaw, byte *const saveVSSpellRollRaw, byte *const resistMagicRollRaw)
{
	STUTTER_LOG_START(int, "EEex::Override_CGameEffect_CheckSave")

	bool extraFeedback = true;

	CBaldurChitin& chitin = **p_g_pBaldurChitin;
	CInfGame& game = *chitin.m_pObjectGame;
	CDerivedStats& targetStats = *pTarget->GetActiveStats();

	// State: Poison || Graphics: Display Special Effect Icon - Poisoned
	if (const uint nEffectId = pEffect->m_effectId;
		(nEffectId == 25 || (nEffectId == 142 && pEffect->m_dWFlags == 6))
		&& ((pTarget->m_nMirrorImages != 0 && (pEffect->m_savingThrow & 0x1000000) == 0) // Bypass mirror image
			|| targetStats.m_nStoneSkins > 0
			|| targetStats.m_nStoneSkinsGolem > 0
		))
	{
		if (extraFeedback) {
			displaySpriteMessage(pTarget, "Poison blocked.");
		}

		return false; // SAVE SUCCEEDED (EFFECT BLOCKED)
	}

	// v2.5
	//if (uint nResistFlags = pEffect->m_flags; (nResistFlags & 1) != 0 && (nResistFlags & 2) == 0) {
	//
	//	sbyte resistMagicRoll = *resistMagicRollRaw & 0x7F;
	//	short nMagicResistance = targetStats.m_nResistMagic;
	//
	//	if (resistMagicRoll < nMagicResistance) {
	//
	//		if ((*resistMagicRollRaw & 0x80) == 0) {
	//
	//			CMessageDisplayTextRef* pMessageDisplayTextRef = newEngineObj<CMessageDisplayTextRef>(
	//				pTarget->GetNameRef(), 0xF00519, 0xBED7D7, 0xBED7D7, -1, pTarget->m_id, pTarget->m_id);
	//
	//			chitin.m_cMessageHandler.AddMessage(pMessageDisplayTextRef, false);
	//			*resistMagicRollRaw = *resistMagicRollRaw | 0x80;
	//		}
	//
	//		return false;
	//	}
	//}

	const uint nResistFlags = pEffect->m_flags;
	const sbyte nResistMagicRoll = *resistMagicRollRaw & 0x7F;
	const short nResistMagic = targetStats.m_nResistMagic;
	const bool bMagicResisted = nResistMagicRoll < nResistMagic;

	// .EFF [+0x5C] BIT3
	// Automatically set by:
	//   Targeting modes 1, 2 (sometimes), and 9

	if ((nResistFlags & 8) != 0 && pEffect->m_sourceId == pTarget->m_id && bMagicResisted
		&& checkNoSavingThrowsAndEvasion(pEffect, pTarget))
	{
		return true; // SAVE FAILED (EFFECT ADDED)
	}

	if ((nResistFlags & 1) != 0 && (nResistFlags & 2) == 0 && bMagicResisted) {

		if ((*resistMagicRollRaw & 0x80) == 0) {

			if (extraFeedback) {
				EngineVal<CString> magicResStr = fetchStrRef(0xF00519);
				displaySpriteMessage(pTarget, std::format("{} ({:d} < {})",
					magicResStr->m_pchData, nResistMagicRoll, nResistMagic).c_str());
			}
			else {
				CMessageDisplayTextRef *const pMessageDisplayTextRef = newEngineObj<CMessageDisplayTextRef>(
					pTarget->GetNameRef(), 0xF00519, 0xBED7D7, 0xBED7D7, -1, pTarget->m_id, pTarget->m_id);

				chitin.m_cMessageHandler.AddMessage(pMessageDisplayTextRef, false);
			}

			*resistMagicRollRaw = *resistMagicRollRaw | 0x80;
		}

		return false; // SAVE SUCCEEDED (EFFECT BLOCKED)
	}

	// .EFF [0x50]
	// Automatically set by:
	//   CProjectileNewScorcher::ApplyEffectsToTarget()
	//     1 -> Target
	//     2 -> Bystander (standing in projectile path)

	if (const uint nJeremyIsAnIdiot = pEffect->m_JeremyIsAnIdiot;
			(nJeremyIsAnIdiot == 1 && (pEffect->m_savingThrow & 0x400) != 0)  // Ignore primary target
		|| (nJeremyIsAnIdiot == 2 && (pEffect->m_savingThrow & 0x800) != 0)) // Ignore secondary target
	{
		return false; // SAVE SUCCEEDED (EFFECT BLOCKED)
	}

	if (checkNoSavingThrowsAndEvasion(pEffect, pTarget)) {
		return true; // SAVE FAILED (EFFECT ADDED)
	}

	short nBestSaveStat = 20;
	int nBestSavesRoll = 0;
	uint saveFeedbackStrRef = 0;

	// Save vs. Death
	if ((pEffect->m_savingThrow & 4) != 0 && targetStats.m_nSaveVSDeath < nBestSaveStat) {

		nBestSaveStat = targetStats.m_nSaveVSDeath;
		nBestSavesRoll = *saveVSDeathRollRaw & 0x7F;

		// BUGFIX: The engine normally checks whether it should output "Save vs. Type" here
		//         via (nBestSaveStat <= nBestSavesRoll). This breaks when the modifiers
		//         later in the function change an initially failed save into a success.
		//
		if ((*saveVSDeathRollRaw & 0x80) == 0) {
			saveFeedbackStrRef = 0xF00517;
			*saveVSWandsRollRaw = *saveVSWandsRollRaw & 0x7F;
			*saveVSPolyRollRaw = *saveVSPolyRollRaw & 0x7F;
			*saveVSBreathRollRaw = *saveVSBreathRollRaw & 0x7F;
			*saveVSSpellRollRaw = *saveVSSpellRollRaw & 0x7F;
			*saveVSDeathRollRaw = *saveVSDeathRollRaw | 0x80;
		}
	}

	// Save vs. Wands
	if ((pEffect->m_savingThrow & 8) != 0 && targetStats.m_nSaveVSWands < nBestSaveStat) {

		nBestSaveStat = targetStats.m_nSaveVSWands;
		nBestSavesRoll = *saveVSWandsRollRaw & 0x7F;

		// BUGFIX: The engine normally checks whether it should output "Save vs. Type" here
		//         via (nBestSaveStat <= nBestSavesRoll). This breaks when the modifiers
		//         later in the function change an initially failed save into a success.
		//
		if ((*saveVSWandsRollRaw & 0x80) == 0) {
			saveFeedbackStrRef = 0xF0051B;
			*saveVSDeathRollRaw = *saveVSDeathRollRaw & 0x7F;
			*saveVSPolyRollRaw = *saveVSPolyRollRaw & 0x7F;
			*saveVSBreathRollRaw = *saveVSBreathRollRaw & 0x7F;
			*saveVSSpellRollRaw = *saveVSSpellRollRaw & 0x7F;
			*saveVSWandsRollRaw = *saveVSWandsRollRaw | 0x80;
		}
	}

	// Save vs. Poly
	if ((pEffect->m_savingThrow & 0x10) != 0 && targetStats.m_nSaveVSPoly < nBestSaveStat) {

		nBestSaveStat = targetStats.m_nSaveVSPoly;
		nBestSavesRoll = *saveVSPolyRollRaw & 0x7F;

		// BUGFIX: The engine normally checks whether it should output "Save vs. Type" here
		//         via (nBestSaveStat <= nBestSavesRoll). This breaks when the modifiers
		//         later in the function change an initially failed save into a success.
		//
		if ((*saveVSPolyRollRaw & 0x80) == 0) {
			saveFeedbackStrRef = 0xF00518;
			*saveVSDeathRollRaw = *saveVSDeathRollRaw & 0x7F;
			*saveVSWandsRollRaw = *saveVSWandsRollRaw & 0x7F;
			*saveVSBreathRollRaw = *saveVSBreathRollRaw & 0x7F;
			*saveVSSpellRollRaw = *saveVSSpellRollRaw & 0x7F;
			*saveVSPolyRollRaw = *saveVSPolyRollRaw | 0x80;
		}
	}

	// Save vs. Breath
	if ((pEffect->m_savingThrow & 2) != 0 && targetStats.m_nSaveVSBreath < nBestSaveStat) {

		nBestSaveStat = targetStats.m_nSaveVSBreath;
		nBestSavesRoll = *saveVSBreathRollRaw & 0x7F;

		// BUGFIX: The engine normally checks whether it should output "Save vs. Type" here
		//         via (nBestSaveStat <= nBestSavesRoll). This breaks when the modifiers
		//         later in the function change an initially failed save into a success.
		//
		if ((*saveVSBreathRollRaw & 0x80) == 0) {
			saveFeedbackStrRef = 0xF00516;
			*saveVSDeathRollRaw = *saveVSDeathRollRaw & 0x7F;
			*saveVSWandsRollRaw = *saveVSWandsRollRaw & 0x7F;
			*saveVSPolyRollRaw = *saveVSPolyRollRaw & 0x7F;
			*saveVSSpellRollRaw = *saveVSSpellRollRaw & 0x7F;
			*saveVSBreathRollRaw = *saveVSBreathRollRaw | 0x80;
		}
	}

	// Save vs. Spell
	if ((pEffect->m_savingThrow & 1) != 0 && targetStats.m_nSaveVSSpell < nBestSaveStat) {

		nBestSaveStat = targetStats.m_nSaveVSSpell;
		nBestSavesRoll = *saveVSSpellRollRaw & 0x7F;

		// BUGFIX: The engine normally checks whether it should output "Save vs. Type" here
		//         via (nBestSaveStat <= nBestSavesRoll). This breaks when the modifiers
		//         later in the function change an initially failed save into a success.
		//
		if ((*saveVSSpellRollRaw & 0x80) == 0) {
			saveFeedbackStrRef = 0xF0051A;
			*saveVSDeathRollRaw = *saveVSDeathRollRaw & 0x7F;
			*saveVSWandsRollRaw = *saveVSWandsRollRaw & 0x7F;
			*saveVSPolyRollRaw = *saveVSPolyRollRaw & 0x7F;
			*saveVSBreathRollRaw = *saveVSBreathRollRaw & 0x7F;
			*saveVSSpellRollRaw = *saveVSSpellRollRaw | 0x80;
		}
	}

	int nBestSavesRollTotal = nBestSavesRoll;
	OStringStreamA extraFeedbackStream{};
	bool alreadyOutputRoll = false;
	const char* feedbackSeparator = "";

	#define outputBonus(name, val)                                \
		if (!alreadyOutputRoll) {                                 \
			alreadyOutputRoll = true;                             \
			extraFeedbackStream << "Roll: " << nBestSavesRoll;    \
			feedbackSeparator = ", ";                             \
		}                                                         \
		extraFeedbackStream << feedbackSeparator << name << ": "; \
		if (val > 0) {                                            \
			extraFeedbackStream << "+";                           \
		}                                                         \
		extraFeedbackStream << val;                               \
		feedbackSeparator = ", ";

	// Improved Invisibility
	//
	// BUGFIX: The engine normally subtracts 4 from nBestSaveStat in the blocks above,
	//         however, this causes a bug when multiple saving throw types are
	//         selected, where a better saving throw stat must be better than or equal
	//         to the improved invisibility bonus (-4) to be used. This really doesn't
	//         matter since no vanilla spells use the mechanic, but fix it anyway in
	//         case some mod uses it.
	//
	if ((targetStats.m_generalState & 0x400000) != 0) {
		nBestSavesRollTotal += 4;
		outputBonus("Improved Invisibility", 4);
	}

	// .EFF [+0x44] - Effect save bonus
	const int nSaveMod = pEffect->m_saveMod;
	nBestSavesRollTotal += nSaveMod;
	if (nSaveMod != 0) {
		outputBonus("Spell Bonus", nSaveMod);
	}

	// Legacy of Bhaal - Removed in v2.6 as part of bugfix
	//if (game.m_options.m_bNightmareMode
	//	&& pTarget->virtual_GetAIType()->m_EnemyAlly >= 30) // GOODCUTOFF
	//{
	//	nBestSavesRoll += 5;
	//}

	// Mage specialist bonus vs. incoming spells
	const uint school = pEffect->m_school;
	if (school != 0 && school == game.m_ruleTables.MapCharacterSpecializationToSchool(
		pTarget->m_baseStats.m_mageSpecialization))
	{
		nBestSavesRollTotal += 2;
		outputBonus("Specialist vs. School", 2);
	}

	// op346
	if (school < 12) {
		const short nSchoolSaveBonus = targetStats.m_nSchoolSaveBonus[school];
		nBestSavesRollTotal += nSchoolSaveBonus;
		if (nSchoolSaveBonus != 0) {
			outputBonus("Creature vs. School", nSchoolSaveBonus);
		}
	}

	CGameSprite* pSourceSprite = nullptr;

	// op219
	if (CGameObject* pSourceObject;
		pEffect->m_sourceId != -1 && CGameObjectArray::GetShare(pEffect->m_sourceId, &pSourceObject) == 0
		&& pSourceObject->virtual_GetObjectType() == CGameObjectType::SPRITE)
	{
		pSourceSprite = reinterpret_cast<CGameSprite*>(pSourceObject);
		const CAIObjectType* pSourceAIType = pSourceObject->virtual_GetAIType();
		const CSelectiveBonus* pFoundBonus = nullptr;

		for (auto pNode = targetStats.m_cProtectionList.m_pNodeHead; pNode != nullptr; pNode = pNode->pNext) {

			const CSelectiveBonus* pBonus = pNode->data;

			// type, checkForNonSprites, noNonSprites, deathMatchAllowance
			if (pSourceAIType->OfType(&pBonus->m_type, false, false, false)) {
				pFoundBonus = pBonus;
				break;
			}
		}

		const short nAITypeBonus = pFoundBonus != nullptr ? static_cast<short>(pFoundBonus->m_bonus) : 0;
		nBestSavesRollTotal += nAITypeBonus;
		if (nAITypeBonus != 0) {
			const CAIObjectType& type = pFoundBonus->m_type;
			const char* bonusName;
			if (type.m_EnemyAlly != 0) {
				bonusName = "Creature vs. Allegiance";
			}
			else if (type.m_General != 0) {
				bonusName = "Creature vs. General";
			}
			else if (type.m_Race != 0) {
				bonusName = "Creature vs. Race";
			}
			else if (type.m_Class != 0) {
				bonusName = "Creature vs. Class";
			}
			else if (type.m_Specifics != 0) {
				bonusName = "Creature vs. Specifics";
			}
			else if (type.m_Gender != 0) {
				bonusName = "Creature vs. Gender";
			}
			else if (type.m_Alignment != 0) {
				bonusName = "Creature vs. Alignment";
			}
			else {
				bonusName = "Creature vs. Everyone";
			}
			outputBonus(bonusName, nAITypeBonus);
		}
	}

	if (nBestSaveStat <= nBestSavesRollTotal) {

		if (saveFeedbackStrRef != 0 && (targetStats.m_generalState & 0x800) == 0) {

			if (extraFeedback) {

				EngineVal<CString> saveStr = fetchStrRef(saveFeedbackStrRef);
				const std::string extraFeedbackStr = extraFeedbackStream.str();

				EngineVal<CString> sourceName = getEffectSourceName(pEffect);
				EngineVal<CString> name = "Unknown";

				if (pSourceSprite != nullptr) {
					*name = pSourceSprite->GetName(true);
				}

				if (extraFeedbackStr.empty()) {
					displaySpriteMessage(pTarget, std::format("{} ({}: {}) : {} <= {}", saveStr->m_pchData,
						sourceName->m_pchData, name->m_pchData, nBestSaveStat, nBestSavesRollTotal).c_str());
				}
				else {
					displaySpriteMessage(pTarget, std::format("{} ({}: {}) : {} <= {} ({})", saveStr->m_pchData,
						sourceName->m_pchData, name->m_pchData, nBestSaveStat, nBestSavesRollTotal, extraFeedbackStr).c_str());
				}
			}
			else {

				if (const uint nTextLevel = game.m_options.m_nEffectTextLevel; (nTextLevel & 1) == 0)
				{
					if ((nTextLevel & 8) != 0) {

						//     Options->Gameplay->Feedback->To-Hit Rolls  [Disabled]
						// and Options->Gameplay->Feedback->State Changes [Enabled]
						// (default config)

						CMessageDisplayTextRef *const pMessageDisplayTextRef = newEngineObj<CMessageDisplayTextRef>(
							pTarget->GetNameRef(), saveFeedbackStrRef, 0xBED7D7, 0xBED7D7, -1, pTarget->m_id, pTarget->m_id);

						chitin.m_cMessageHandler.AddMessage(pMessageDisplayTextRef, false);
					}
				}
				else {

					// Options->Gameplay->Feedback->To-Hit Rolls [Enabled]

					displaySpriteMessage(pTarget, std::format("{} : {}",
						fetchStrRef(saveFeedbackStrRef)->m_pchData, nBestSavesRollTotal).c_str());
				}
			}
		}

		return false; // SAVE SUCCEEDED (EFFECT BLOCKED)
	}

	return true; // SAVE FAILED (EFFECT ADDED)

	STUTTER_LOG_END
}

void __cdecl EEex::Override_chWriteInifile() {
	if (*p_optionsHaveChanged != 0) {
		_iobuf *const buf = p_OpenIniFile("Baldur.lua", "wb");
		if (buf != nullptr) {
			lua_State *const L = luaState();
			lua_getglobal(L, "printIni");
			lua_pushlightuserdata(L, buf);
			lua_callk(L, 1, 0, 0, nullptr);
			fclose(buf);
		}
	}
	*p_optionsHaveChanged = 0;
}

void __cdecl EEex::Override_crashHandler(EXCEPTION_POINTERS* pExceptionPointers) {
	DumpCrashInfo(pExceptionPointers);
}

int __cdecl EEex::Override_fontWrap(
	char* text,
	SDL_Rect* r,
	SDL_Rect* rClip,
	int* horizontalAlignment,
	int* verticalAlignment,
	font_t* font,
	int* pointSize,
	letter_t* letters,
	int* nlines,
	int* nletters,
	int* pointIndex,
	bool* scale,
	adjustmentData_t* adjustData,
	int indent,
	bool bUseFontSizeFloor)
{
	const int maxLines = (*verticalAlignment >> 16) & 0xFFF;
	*verticalAlignment &= 0xFFFF;

	if (r->h == 0xFFFFFF)
	{
		*verticalAlignment = 0;
	}

	SDL_Rect rTransformed;
	SDL_Rect rClipTransformed;

	p_DrawTransformToScreen(r, &rTransformed);
	p_DrawTransformToScreen(rClip, &rClipTransformed);

	int nAlignAdjX = 0;

	if ((*horizontalAlignment & 4) != 0) {
		nAlignAdjX = rClipTransformed.w - rClipTransformed.x;
	}

	if ((*horizontalAlignment & 8) != 0) {
		nAlignAdjX = rTransformed.w;
	}

	int nAlignAdjY = 0;

	if ((*verticalAlignment & 4) != 0) {
		nAlignAdjY = rClipTransformed.h - rClipTransformed.y;
	}

	if ((*verticalAlignment & 8) != 0) {
		nAlignAdjY = rTransformed.h;
	}

	*horizontalAlignment = *horizontalAlignment & 0xFFFFFFF3; // Unset 0x4 | 0x8
	*verticalAlignment = *verticalAlignment & 0xFFFFFFF3; // Unset 0x4 | 0x8

	int nFinalPoint = static_cast<int>(p_DrawTransformToScreenH(static_cast<float>(*pointSize)));

	if (bUseFontSizeFloor)
	{
		nFinalPoint = (std::max)(10, nFinalPoint);
	}

	nFinalPoint = (std::min)(nFinalPoint, 79);
	nFinalPoint = static_cast<int>(floor(nFinalPoint));

	line_metric *const pNewLineMetrics = font->newLineMetrics;
	int lastLineHeight;

	bool wasBad = false;

	for (; nFinalPoint > 1 && (nAlignAdjX != 0 || nAlignAdjY != 0); --nFinalPoint)
	{
		line_metric *const pNewLineMetric = &pNewLineMetrics[nFinalPoint];
		const float fLineHeight = pNewLineMetric->ascent - pNewLineMetric->descent + pNewLineMetric->line_spacing - 0.001f;

		if (nAlignAdjY < 1 || fLineHeight <= nAlignAdjY)
		{
			*nlines = p_wordwrap(letters, 0x40000, nletters, text, rTransformed.w, font, nFinalPoint, *pointIndex, maxLines, &lastLineHeight, adjustData, indent);

			if
			(
				(nAlignAdjY < 1 || *nlines * fLineHeight <= nAlignAdjY)
				&&
				(nAlignAdjX < 1 || letters->w <= nAlignAdjX)
			)
			{
				if (wasBad)
				{
					FPrint("Good: [available width: %d, num lines: %d, line height: %.02f, text align x: %d, text align y: %d, text width: %d]\n", rTransformed.w, *nlines, fLineHeight, nAlignAdjX, nAlignAdjY, letters->w);
				}

				break;
			}
		}

		FPrint("Reducing point: [available width: %d, num lines: %d, line height: %.02f, text align x: %d, text align y: %d, text width: %d, text: \"%s\"]\n", rTransformed.w, *nlines, fLineHeight, nAlignAdjX, nAlignAdjY, letters->w, text);

		*nlines = p_wordwrap(letters, 0x40000, nletters, text, 0x7FFFFFFF, font, nFinalPoint, *pointIndex, maxLines, &lastLineHeight, adjustData, indent);

		FPrint("With unlimited width: [available width: %d, num lines: %d, line height: %.02f, text align x: %d, text align y: %d, text width: %d]\n", rTransformed.w, *nlines, fLineHeight, nAlignAdjX, nAlignAdjY, letters->w);

		wasBad = true;
	}

	if (*nletters == 0)
	{
		*nlines = p_wordwrap(letters, 0x40000, nletters, text, rTransformed.w, font, nFinalPoint, *pointIndex, maxLines, &lastLineHeight, adjustData, indent);
	}

	r->x = rTransformed.x;
	r->y = rTransformed.y;
	r->w = rTransformed.w;
	r->h = rTransformed.h;
	rClip->x = rClipTransformed.x;
	rClip->y = rClipTransformed.y;
	rClip->w = rClipTransformed.w;
	rClip->h = rClipTransformed.h;
	*pointSize = nFinalPoint;

	line_metric *const pNewLineMetric = &pNewLineMetrics[nFinalPoint];
	const int nLineHeight = static_cast<int>(ceil(pNewLineMetric->ascent - pNewLineMetric->descent + pNewLineMetric->line_spacing));
	return nLineHeight * *nlines;
}

#undef fprintf

int __cdecl EEex::Override_Infinity_WriteINILine(lua_State* L) {
	_iobuf *const buf = reinterpret_cast<_iobuf*>(lua_touserdata(L, 1));
	const char *const line = lua_tolstring(L, 2, nullptr);
	fprintf(buf, "%s", line);
	return 0;
}

#define fprintf error

void __cdecl EEex::Override_uiDoFile(char* fileName) {

	lua_State *const L = *p_g_lua;

	EngineVal<CString> fullFileName{};
	fullFileName->Format("%s.lua", fileName);

	const CResRef resref { fileName };
	CRes *const pRes = p_dimmGetResObject(&resref, 0x409, false);

	if (pRes != nullptr) {

		const char *const pResBuffer = reinterpret_cast<char*>(pRes->Demand());

		if (luaL_loadbufferx(L, pResBuffer, pRes->nSize, fullFileName->m_pchData, nullptr) == LUA_OK) {

			if (lua_pcallk(L, 0, -1, 0, 0, nullptr) != LUA_OK) {

				const char *const pErrorMessage = lua_tolstring(L, -1, nullptr);

				if (pErrorMessage != nullptr) {
					p_SDL_ShowSimpleMessageBox(0x10, CChitin::p_m_sGameName->m_pchData, pErrorMessage, (*p_g_pBaldurChitin)->cVideo.pCurrentMode->m_pWindow);
					p_SDL_Log("Error [%s] in %s", pErrorMessage, fullFileName->m_pchData);
				}
			}
		}
		else {
			const char *const pErrorMessage = lua_tolstring(L, -1, nullptr);
			p_SDL_ShowSimpleMessageBox(0x10, CChitin::p_m_sGameName->m_pchData, pErrorMessage, (*p_g_pBaldurChitin)->cVideo.pCurrentMode->m_pWindow);
			p_SDL_Log("Err: %s", pErrorMessage);
		}

		pRes->virtual_Dump();
	}

	EngineVal<CString> langFile{};
	langFile->Format("L_%s", static_cast<char*>(*p_lang));

	if (_stricmp(fileName, langFile->m_pchData) == 0) {
		luaCallProtected(L, 0, 0, [&](int _) {
			lua_getglobal(L, "EEex_Menu_LuaHook_AfterTranslationLoaded"); // 1 [ ..., EEex_Menu_LuaHook_AfterTranslationLoaded ]
		});
	}
	else if (_stricmp(fileName, "util") == 0) {
		luaCallProtected(L, 0, 0, [&](int _) {
			lua_getglobal(L, "EEex_Menu_LuaHook_AfterUtilLoaded");        // 1 [ ..., EEex_Menu_LuaHook_AfterUtilLoaded ]
		});
	}
}

/////////////////////////////
//          Hooks          //
/////////////////////////////

///////////////
// Actionbar //
///////////////

static void handleOp404() {

	CInfGame *const pGame = (*p_g_pBaldurChitin)->m_pObjectGame;

	const CTypedPtrList<CPtrList, long> *const selectedList = &pGame->m_group.m_memberList;
	if (selectedList->m_nCount != 1) {
		return;
	}

	CGameSprite* pSprite;
	if (CGameObjectArray::GetShare(selectedList->m_pNodeHead->data, reinterpret_cast<CGameObject**>(&pSprite)) != 0) {
		return;
	}

	auto& buttonTypeOverrides = exStatDataMap[pSprite->GetActiveStats()].buttonTypeOverrides;
	int *const aButtonTypes = pGame->m_cButtonArray.m_buttonTypes;

	for (auto& [buttonType, overrideType] : buttonTypeOverrides) {

		for (int nButtonIndex = 0; nButtonIndex <= 11; ++nButtonIndex) {

			if (aButtonTypes[nButtonIndex] == buttonType) {
				aButtonTypes[nButtonIndex] = overrideType;
			}
		}
	}
}

static void handleOp405(const int config) {

	CInfGame *const pGame = (*p_g_pBaldurChitin)->m_pObjectGame;

	const CTypedPtrList<CPtrList, long> *const selectedList = &pGame->m_group.m_memberList;
	if (selectedList->m_nCount != 1) {
		return;
	}

	CGameSprite* pSprite;
	if (CGameObjectArray::GetShare(selectedList->m_pNodeHead->data, reinterpret_cast<CGameObject**>(&pSprite)) != 0) {
		return;
	}

	auto& buttonIndexOverrides = exStatDataMap[pSprite->GetActiveStats()].buttonIndexOverrides;
	int *const aButtonTypes = pGame->m_cButtonArray.m_buttonTypes;

	for (auto& [buttonIndex, overrideType, targetConfig] : buttonIndexOverrides) {

		if (targetConfig == -1) {
			if (config < 0 || config > 19) {
				continue;
			}
		}
		else if (targetConfig != config) {
			continue;
		}

		aButtonTypes[buttonIndex] = overrideType;
	}
}

void EEex::Actionbar_Hook_OnStateUpdated(int config, int state) {

	if (actionbarIgnoreEngineStartup) {
		actionbarIgnoreEngineStartup = false;
		return;
	}

	if (EEex::Actionbar_SuppressingListeners) {
		return;
	}

	// op404
	handleOp404();

	// op405
	handleOp405(config);

	// Lua hook
	lua_State *const L = luaState();
	luaCallProtected(L, 2, 0, [&](int _) {
		lua_getglobal(L, "EEex_Actionbar_LuaHook_StateUpdating");
		lua_pushinteger(L, config);
		lua_pushinteger(L, state);
	});
}

////////////////
// Game State //
////////////////

void initStats();

void EEex::GameState_Hook_OnInitialized() {

	STUTTER_LOG_START(void, "EEex::GameState_Hook_OnInitialized")

	initStats();

	lua_State *const L = luaState();
	luaCallProtected(L, 0, 0, [&](int _) {
		lua_getglobal(L, "EEex_GameState_LuaHook_OnInitialized");
	});

	STUTTER_LOG_END
}

void addNextUUIDLocal(CVariableHash* pVariables) {
	EngineVal<CVariable> variable;
	variable->m_name.set("EEEX_NEXTUUID");
	variable->m_intValue = static_cast<int>(nextUUID);
	variable->m_dWValue = static_cast<unsigned int>(nextUUID >> 32);
	pVariables->AddKey(variable);
}

void updateNextUUIDLocal() {

	CVariableHash *const pGlobalVariables = &(*p_g_pBaldurChitin)->m_pObjectGame->m_variables;
	CVariable *const pVariable = pGlobalVariables->FindKey(EngineVal<CString, false>{"EEEX_NEXTUUID"});

	if (pVariable == nullptr) {
		addNextUUIDLocal(pGlobalVariables);
	}
	else {
		pVariable->m_intValue = static_cast<int>(nextUUID);
		pVariable->m_dWValue = static_cast<unsigned int>(nextUUID >> 32);
	}
}

void EEex::GameState_Hook_OnAfterGlobalVariablesUnmarshalled() {

	STUTTER_LOG_START(void, "EEex::GameState_Hook_OnAfterGlobalVariablesUnmarshalled")

	CVariableHash *const pGlobalVariables = &(*p_g_pBaldurChitin)->m_pObjectGame->m_variables;
	CVariable *const pVariable = pGlobalVariables->FindKey(EngineVal<CString, false>{"EEEX_NEXTUUID"});

	if (pVariable == nullptr) {
		nextUUID = 0;
		addNextUUIDLocal(pGlobalVariables);
	}
	else {
		nextUUID = (static_cast<uint64_t>(pVariable->m_dWValue) << 32) | pVariable->m_intValue;
	}

	STUTTER_LOG_END
}

///////////
// Stats //
///////////

void EEex::Stats_Hook_OnConstruct(CDerivedStats* pStats) {
	STUTTER_LOG_START(void, "EEex::Stats_Hook_OnConstruct")
	STUTTER_LOG_END
}

void EEex::Stats_Hook_OnDestruct(CDerivedStats* pStats) {

	STUTTER_LOG_START(void, "EEex::Stats_Hook_OnDestruct")

	exStatDataMap.erase(pStats);

	STUTTER_LOG_END
}

// Assuming m_derivedStats is being reloaded (true as of v2.6)
void EEex::Stats_Hook_OnReload(CGameSprite* pSprite) {

	STUTTER_LOG_START(void, "EEex::Stats_Hook_OnReload")

	ExStatData& exStatData = exStatDataMap[&pSprite->m_derivedStats];

	// op280
	exStatData.forcedWildSurgeNumber = 0;
	exStatData.suppressWildSurgeVisuals = false;

	// Extended spell states, set via op328 + op335
	exStatData.exSpellStates.clear();

	// op401
	auto& exStatValues = exStatData.exStatValues;
	for (auto& [id, info] : exStatInfoMap) {
		exStatValues[id] = info.def;
	}

	// op403
	exStatData.screenEffects.clear();

	// op404
	exStatData.buttonTypeOverrides.clear();

	// op405
	exStatData.buttonIndexOverrides.clear();

	// op408
	exStatData.projectileMutatorEffects.clear();

	// op409
	exStatData.enableActionListenerEffects.clear();

	STUTTER_LOG_END
}

void EEex::Stats_Hook_OnEqu(CDerivedStats* pStats, CDerivedStats* pOtherStats) {

	STUTTER_LOG_START(void, "EEex::Stats_Hook_OnEqu")

	ExStatData& exStatData = exStatDataMap[pStats];
	ExStatData& otherExStatData = exStatDataMap[pOtherStats];

	// op280
	exStatData.forcedWildSurgeNumber = otherExStatData.forcedWildSurgeNumber;
	exStatData.suppressWildSurgeVisuals = otherExStatData.suppressWildSurgeVisuals;

	// Extended spell states, set via op328 + op335
	auto& exSpellStates = exStatData.exSpellStates;
	auto& otherExSpellStates = otherExStatData.exSpellStates;

	exSpellStates.clear();

	for (const uint exSpellState : otherExSpellStates) {
		exSpellStates.emplace(exSpellState);
	}

	// op401
	auto& exStatValues = exStatData.exStatValues;
	auto& otherExStatValues = otherExStatData.exStatValues;

	for (auto& [id, info] : exStatInfoMap) {
		exStatValues[id] = otherExStatValues[id];
	}

	// op403
	auto& screenEffects = exStatData.screenEffects;
	auto& otherScreenEffects = otherExStatData.screenEffects;
	screenEffects.clear();

	for (auto pOtherEffect : otherScreenEffects) {
		screenEffects.emplace_back(pOtherEffect);
	}

	// op404
	auto& buttonTypeOverrides = exStatData.buttonTypeOverrides;
	auto& otherButtonTypeOverrides = otherExStatData.buttonTypeOverrides;
	buttonTypeOverrides.clear();

	for (auto& otherButtonTypeOverride : otherButtonTypeOverrides) {
		buttonTypeOverrides.emplace_back(otherButtonTypeOverride);
	}

	// op405
	auto& buttonIndexOverrides = exStatData.buttonIndexOverrides;
	auto& otherButtonIndexOverrides = otherExStatData.buttonIndexOverrides;
	buttonIndexOverrides.clear();

	for (auto& otherButtonIndexOverride : otherButtonIndexOverrides) {
		buttonIndexOverrides.emplace_back(otherButtonIndexOverride);
	}

	// op408
	auto& projectileMutatorEffects = exStatData.projectileMutatorEffects;
	auto& otherProjectileMutatorEffects = otherExStatData.projectileMutatorEffects;
	projectileMutatorEffects.clear();

	for (auto pOtherProjectileMutatorEffects : otherProjectileMutatorEffects) {
		projectileMutatorEffects.emplace_back(pOtherProjectileMutatorEffects);
	}

	// op409
	auto& enableActionListenerEffects = exStatData.enableActionListenerEffects;
	auto& otherEnableActionListenerEffects = otherExStatData.enableActionListenerEffects;
	enableActionListenerEffects.clear();

	for (auto& otherEnableActionListener : otherEnableActionListenerEffects) {
		auto& data = enableActionListenerEffects.emplace_back();
		strcpy_s(data.funcName, sizeof(data.funcName), otherEnableActionListener.funcName);
		data.pEffect = otherEnableActionListener.pEffect;
	}

	STUTTER_LOG_END
}

void EEex::Stats_Hook_OnPlusEqu(CDerivedStats* pStats, CDerivedStats* pOtherStats) {

	STUTTER_LOG_START(void, "EEex::Stats_Hook_OnPlusEqu")

	ExStatData& exStatData = exStatDataMap[pStats];
	ExStatData& otherExStatData = exStatDataMap[pOtherStats];

	// op280
	if (otherExStatData.forcedWildSurgeNumber != 0) {
		exStatData.forcedWildSurgeNumber = otherExStatData.forcedWildSurgeNumber;
	}

	if (otherExStatData.suppressWildSurgeVisuals) {
		exStatData.suppressWildSurgeVisuals = true;
	}

	// Extended spell states, set via op328 + op335
	auto& exSpellStates = exStatData.exSpellStates;
	auto& otherExSpellStates = otherExStatData.exSpellStates;

	for (const uint exSpellState : otherExSpellStates) {
		exSpellStates.emplace(exSpellState);
	}

	// op401
	auto& exStatValues = exStatData.exStatValues;
	auto& otherExStatValues = otherExStatData.exStatValues;
	for (auto& [id, info] : exStatInfoMap) {
		int& val = exStatValues[id];
		val = clamp(clampedSum(val, otherExStatValues[id]), info.min, info.max);
	}

	// op403
	auto& screenEffects = exStatData.screenEffects;
	auto& otherScreenEffects = otherExStatData.screenEffects;
	for (auto pOtherEffect : otherScreenEffects) {
		screenEffects.emplace_back(pOtherEffect);
	}

	// op404
	auto& buttonTypeOverrides = exStatData.buttonTypeOverrides;
	auto& otherButtonTypeOverrides = otherExStatData.buttonTypeOverrides;
	for (auto& otherButtonTypeOverride : otherButtonTypeOverrides) {
		buttonTypeOverrides.emplace_back(otherButtonTypeOverride);
	}

	// op405
	auto& buttonIndexOverrides = exStatData.buttonIndexOverrides;
	auto& otherButtonIndexOverrides = otherExStatData.buttonIndexOverrides;
	for (auto& otherButtonIndexOverride : otherButtonIndexOverrides) {
		buttonIndexOverrides.emplace_back(otherButtonIndexOverride);
	}

	// op408
	auto& projectileMutatorEffects = exStatData.projectileMutatorEffects;
	auto& otherProjectileMutatorEffects = otherExStatData.projectileMutatorEffects;
	for (auto pOtherProjectileMutatorEffects : otherProjectileMutatorEffects) {
		projectileMutatorEffects.emplace_back(pOtherProjectileMutatorEffects);
	}

	// op409
	auto& enableActionListenerEffects = exStatData.enableActionListenerEffects;
	auto& otherEnableActionListenerEffects = otherExStatData.enableActionListenerEffects;
	for (auto& otherEnableActionListener : otherEnableActionListenerEffects) {
		auto& data = enableActionListenerEffects.emplace_back();
		strcpy_s(data.funcName, sizeof(data.funcName), otherEnableActionListener.funcName);
		data.pEffect = otherEnableActionListener.pEffect;
	}

	STUTTER_LOG_END
}

int EEex::Stats_Hook_OnGettingUnknown(CDerivedStats* pStats, int nStatId) {

	STUTTER_LOG_START(int, "EEex::Stats_Hook_OnGettingUnknown")

	auto& exStatValues = exStatDataMap[pStats].exStatValues;
	if (auto exStatValuePair = exStatValues.find(nStatId); exStatValuePair != exStatValues.end()) {
		return exStatValuePair->second;
	}

	return 0;

	STUTTER_LOG_END
}

//uint CDerivedStats::Override_GetExtState()
//{
//	uint nAssembledExtState = 0;
//
//	for (int nExtStateBitI = 31; nExtStateBitI >= 0; --nExtStateBitI, nAssembledExtState <<= 1)
//	{
//		const uint nExtStateBitIndex = (*p_extstate_bits)[nExtStateBitI];
//
//		if (nExtStateBitIndex >= 256)
//		{
//			continue;
//		}
//
//		const uint nPackedByteIndex = nExtStateBitIndex / 32;
//		const uint nPackedBitMask = 1 << (nExtStateBitIndex % 32);
//
//		if ((this->m_spellStates[nPackedByteIndex] & nPackedBitMask) != 0)
//		{
//			nAssembledExtState |= 1;
//		}
//	}
//
//	return nAssembledExtState;
//}

static bool getExtendedSpellState(CDerivedStats *const pStats, uint bit)
{
	std::unordered_set<uint>& exSpellStates = exStatDataMap[pStats].exSpellStates;
	return exSpellStates.contains(bit);
}

int CDerivedStats::Override_GetSpellState(uint bit)
{
	if (bit >= 256)
	{
		return getExtendedSpellState(this, bit);
	}

	const uint nPackedByteIndex = bit / 32;
	const uint nPackedBitMask = 1 << (bit % 32);

	return (this->m_spellStates[nPackedByteIndex] & nPackedBitMask) != 0;
}

//void CDerivedStats::Override_SetExtState(uint bit)
//{
//	const uint nBitIndex = (*p_extstate_bits)[bit + 18];
//
//	if (nBitIndex >= 256)
//	{
//		return;
//	}
//
//	const uint nPackedByteIndex = nBitIndex / 32;
//	const uint nPackedBitMask = 1 << (nBitIndex % 32);
//
//	this->m_spellStates[nPackedByteIndex] |= nPackedBitMask;
//}

static int setExtendedSpellState(CDerivedStats *const pStats, uint bit)
{
	std::unordered_set<uint>& exSpellStates = exStatDataMap[pStats].exSpellStates;

	if (exSpellStates.contains(bit))
	{
		return 0;
	}

	exSpellStates.emplace(bit);
	return 1;
}

int CDerivedStats::Override_SetSpellState(uint bit)
{
	if (bit >= 256)
	{
		return setExtendedSpellState(this, bit);
	}

	const uint nPackedByteIndex = bit / 32;
	const uint nPackedBitMask = 1 << (bit % 32);

	if ((this->m_spellStates[nPackedByteIndex] & nPackedBitMask) != 0)
	{
		return 0;
	}

	this->m_spellStates[nPackedByteIndex] |= nPackedBitMask;
	return 1;
}

////////////
// Opcode //
////////////

//-------------------------------------------------------------------------------------------------------------------//
// op25 / op78 / op98 / op232 / op272 - param2 BIT16: Haste/Slow-neutral timing                                      //
//-------------------------------------------------------------------------------------------------------------------//
//                                                                                                                   //
// Why vanilla timing depends on Haste / Slow (every fact below is proven for BG:EE / BG2:EE / IWD:EE v2.7.3.0):     //
//                                                                                                                   //
//   * CGameSprite::ProcessEffectList() sets m_AISpeed to AI_SPEED_SLOWED (3), AI_SPEED_HASTED (0) or                //
//     AI_SPEED_NORMAL (1). CGameSprite::DoAIUpdate() only lets a sprite run its AI update on the chitin ticks where //
//     (m_AISpeed & tick) == (m_AISpeed & m_id), and CTimerWorld::UpdateTime() advances m_gameTime on even chitin    //
//     ticks only. So a sprite gets 1 AI update per game tick at normal speed, 2 hasted, and 1 every 2 slowed.       //
//                                                                                                                   //
//   * op25 / op78 / op98 / op272 add a CPersistantEffect{Poison,Disease,Regeneration,ApplyEffect} to                //
//     m_derivedStats.m_cRegeneratedPersistantEffectList. The list is rebuilt on every full effect list pass, and    //
//     m_duration / the m_periodCounter phase are derived from game time when it is. But the "one second" step is    //
//     not: CPersistantEffectListRegenerated::AIUpdate() runs once per ProcessEffectList() call, sets each effect's  //
//     m_counter to the list's m_nCounter (+1 per call), and each AIUpdate() processes a second when                 //
//     (m_counter + k) % 15 == 0 (k = 2 for poison, 1 for the others). That per-AI-update counter is the coupling.   //
//                                                                                                                   //
//   * op232 adds a CContingency to m_derivedStats.m_cContingencyList. Status conditions are only polled by          //
//     CContingencyList::Process() once CGameSprite::m_nLastContingencyCheck runs out, which ContingencyCheck()      //
//     counts down by 1 per CGameSprite::ProcessAI() from the reset value Process() writes (100): every 101 AI       //
//     updates. CGameAIBase::ApplyTriggers() also reaches Process(), but only on script passes, gated by the same    //
//     countdown.                                                                                                    //
//                                                                                                                   //
// With param2 BIT16 set, EEex replaces those AI-update clocks with game time, so the effects tick exactly like      //
// vanilla does at normal speed whatever the sprite's Haste / Slow state:                                            //
//                                                                                                                   //
//   * Persistent effects advance one second each time m_gameTime crosses a multiple of 15 (at most one second per   //
//     update: like vanilla, no catch-up after the sprite was not processed for a while), and their m_duration is    //
//     decremented by the elapsed game ticks. Rest / area re-entry (CGameSprite::HandlePersistantEffects(), from     //
//     CompressTime()) keeps the vanilla behavior, which already processes nDelta / 15 game seconds.                 //
//                                                                                                                   //
//   * Neutral contingencies are polled by a separate pass every (vanilla reset value + 1) game ticks.               //
//                                                                                                                   //
// Vanilla only reads the low word of param2 for op25 / op78 / op98 / op272 and its low byte / word for op232, so    //
// BIT16 is ignored without EEex. op177 / op182 / op183 / op283 call their decoded .EFF child's ApplyEffect()        //
// directly: the persistent effect hooks sit inside the child ApplyEffect() functions, and a CContingency keeps a    //
// full copy of its effect (m_parentEffect), so .EFF children are covered without keeping a pointer to the child     //
// effect (which is deleted right after).                                                                            //
//                                                                                                                   //
//-------------------------------------------------------------------------------------------------------------------//

// param2 (CGameEffect::m_dWFlags) bit that selects the Haste/Slow-neutral timing
constexpr uint NEUTRAL_TIMING_PARAM2_FLAG = 0x10000;

// Game ticks per game second: the engine's `/ 15` (0x88888889 multiplier) and `imul ecx, edx, 0xf` in every
// persistent effect AIUpdate() (validated at runtime by EEex_Opcode_Patch.lua)
constexpr uint ENGINE_TICKS_PER_SECOND = 15;

// Stored in CPersistantEffect::m_numDamage to mark a neutral persistent effect. These four classes never initialize
// or read m_numDamage (only Copy() copies it, member-wise), so EEex owns the field for them. Every object created at
// the hooked AddTail() sites gets either this value or 0.
constexpr short NEUTRAL_PERSISTANT_EFFECT_MARKER = 0x4E54; // 'N' 'T'

// The generated headers stop at CPersistantEffect; the four classes derive from CPersistantEffectDamage, whose layout
// this mirrors (validated at runtime by EEex_Opcode_Patch.lua). Never instantiated, only used to reach m_duration
// through a pointer to an engine object.
struct CPersistantEffectDamageLayout : CPersistantEffect {
	__int16 m_type;
	__int16 m_maxDamage;
	__int16 m_damage;
	int m_duration; // Game ticks left (end - m_gameTime when the regenerated list was rebuilt)
};

static_assert(sizeof(CPersistantEffect) == 0x20, "CPersistantEffect changed size, re-audit the neutral timing");
static_assert(offsetof(CPersistantEffect, m_numDamage) == 0x10, "CPersistantEffect::m_numDamage moved, re-audit the neutral timing");
static_assert(offsetof(CPersistantEffect, m_counter) == 0x1C, "CPersistantEffect::m_counter moved, re-audit the neutral timing");
static_assert(offsetof(CPersistantEffectDamageLayout, m_duration) == 0x28, "CPersistantEffectDamage::m_duration moved, re-audit the neutral timing");
static_assert(sizeof(CPersistantEffectDamageLayout) == 0x30, "CPersistantEffectDamage changed size, re-audit the neutral timing");

// vtables of the objects that went through EEex::Opcode_Hook_OnPersistantEffectAddTail(): exactly the four
// neutral-capable classes. m_cRegeneratedPersistantEffectList also holds PushPull's CPersistantEffectMove, whose
// m_numDamage is never initialized, so the marker alone is only trusted on objects of a learned class.
static std::unordered_set<const void*> neutralCapablePersistantEffectVTables{};

// The contingency list a neutral op232 pass is currently processing (see EEex::Opcode_Hook_ContingencyCheck())
static thread_local const CContingencyList* neutralContingencyPassList = nullptr;

static uint getGameTime() {
	return (*p_g_pBaldurChitin)->m_pObjectGame->m_worldTime.m_gameTime;
}

static bool isNeutralTimingEffect(const CGameEffect *const pEffect) {
	return (pEffect->m_dWFlags & NEUTRAL_TIMING_PARAM2_FLAG) != 0;
}

static bool isNeutralPersistantEffect(const CPersistantEffect *const pPersistantEffect) {
	return pPersistantEffect->m_numDamage == NEUTRAL_PERSISTANT_EFFECT_MARKER
		&& neutralCapablePersistantEffectVTables.contains(*reinterpret_cast<const void* const*>(pPersistantEffect));
}

// vtbl[0] is MSVC's scalar deleting destructor. The engine calls it with flag 1 (destruct + free); the generated
// CPersistantEffect::vtbl::Destruct declaration omits that flag parameter.
static void deletePersistantEffect(CPersistantEffect *const pPersistantEffect) {
	using ScalarDeletingDestructor = void(__fastcall*)(CPersistantEffect*, unsigned int);
	(*reinterpret_cast<ScalarDeletingDestructor* const*>(pPersistantEffect))[0](pPersistantEffect, 1);
}

// Called right before CGameEffect{Poison,Regeneration,Disease,RepeatingApplyEffect}::ApplyEffect() AddTail()s the
// persistent effect it created to pSprite->m_derivedStats.m_cRegeneratedPersistantEffectList (the five call sites).
// `pPersistantEffect` is nullptr when the engine's operator new failed.
void EEex::Opcode_Hook_OnPersistantEffectAddTail(CGameEffect* pEffect, CPersistantEffect* pPersistantEffect) {

	STUTTER_LOG_START(void, "EEex::Opcode_Hook_OnPersistantEffectAddTail")

	if (pPersistantEffect == nullptr) {
		return;
	}

	// Learn the class (see neutralCapablePersistantEffectVTables)
	neutralCapablePersistantEffectVTables.insert(*reinterpret_cast<const void* const*>(pPersistantEffect));

	if (isNeutralTimingEffect(pEffect)) {
		pPersistantEffect->m_numDamage = NEUTRAL_PERSISTANT_EFFECT_MARKER;
		// m_counter is overwritten before every vanilla AIUpdate(); for a neutral effect EEex keeps the m_gameTime up
		// to which its m_duration has been accounted there. A new effect is accounted up to now: its m_duration was
		// just computed from the current game time.
		pPersistantEffect->m_counter = static_cast<int>(getGameTime());
	}
	else {
		pPersistantEffect->m_numDamage = 0; // Vanilla leaves it uninitialized; make sure garbage never looks like the marker
	}

	STUTTER_LOG_END
}

// Reimplements CPersistantEffectListRegenerated::AIUpdate() (51 instructions, validated in full by
// EEex_Opcode_Patch.lua), in the very same order:
//
//     for each node:
//         if (!pEffect->m_deleted) {
//             pEffect->m_counter = this->m_nCounter;
//             pEffect->AIUpdate(pSprite, nDelta);
//             if (!pEffect->m_deleted && !pEffect->m_done) continue;
//         }
//         this->RemoveAt(node); delete pEffect;
//     ++this->m_nCounter;
//
// Non-neutral effects get exactly that. For neutral effects outside CompressTime(), the inputs of the vanilla AIUpdate()
// are replaced so that its own code processes one second per game second (see the comment block above). Every
// persistent effect AIUpdate() starts with (validated at runtime):
//
//     old = m_duration; m_counter += k (k in [1, 14]); m_duration -= nDelta
//     seconds = nDelta / 15
//     if (m_duration <= 0 || m_duration > old) { m_done = 1; seconds = old / 15 }
//     if (seconds == 0 && m_counter % 15 != 0) return
//     if (m_counter % 15 == 0) { ++seconds; m_counter = 0 }
//     if (m_duration <= 0) seconds += m_duration / 15
//     process min(seconds, cap) seconds
//
// With m_counter = 0 the `% 15` boundary never triggers (k is in [1, 14]), so:
//   * a game second boundary was crossed: nDelta = 15 and m_duration += 15 - elapsed, so exactly one second is
//     processed and the expiry logic sees exactly m_duration - elapsed (the vanilla normal-speed tail behavior: a tick
//     on the expiring update when its boundary is reached, none after);
//   * no boundary was crossed: nDelta = elapsed (< 15), so m_duration is accounted and no second is processed.
static void updateRegeneratedPersistantEffects(CPersistantEffectListRegenerated *const pList, CGameSprite *const pSprite,
	const int nDelta, const bool bCompressingTime)
{
	const uint nNow = getGameTime();

	// Whether m_gameTime crossed a multiple of ENGINE_TICKS_PER_SECOND since this sprite's previous update (at most one
	// second per update, like vanilla: no catch-up after the sprite was not processed for a while)
	ExSpriteData& exData = exSpriteDataMap[pSprite];
	bool bSecondBoundaryCrossed = false;
	if (!bCompressingTime && exData.lastPersistantEffectsUpdateTick.has_value()) {
		const uint nLast = *exData.lastPersistantEffectsUpdateTick;
		bSecondBoundaryCrossed = nNow >= nLast && nNow / ENGINE_TICKS_PER_SECOND != nLast / ENGINE_TICKS_PER_SECOND;
	}
	// Also after CompressTime(): the time it compressed is processed by the vanilla delta there, not again here
	exData.lastPersistantEffectsUpdateTick = nNow;

	using CNode = CTypedPtrList<CPtrList, CPersistantEffect*>::CNode;

	for (CNode* pNode = pList->m_pNodeHead; pNode != nullptr;) {

		CNode *const pPosition = pNode;
		pNode = pNode->pNext;
		CPersistantEffect *const pEffect = pPosition->data;

		if (pEffect->m_deleted == 0) {

			const bool bNeutral = isNeutralPersistantEffect(pEffect);
			// The m_gameTime this neutral effect's m_duration is accounted up to (read before the vanilla overwrite)
			const uint nAccountedUntil = static_cast<uint>(pEffect->m_counter);

			pEffect->m_counter = static_cast<int>(pList->m_nCounter);
			int nEffectDelta = nDelta;

			if (bNeutral && !bCompressingTime) {

				const uint nElapsed = nNow >= nAccountedUntil ? nNow - nAccountedUntil : 0;
				pEffect->m_counter = 0; // Never a vanilla `% 15` boundary (k is in [1, 14])

				if (bSecondBoundaryCrossed) {
					// One second: nDelta = 15, with m_duration pre-adjusted so that `m_duration -= nDelta` subtracts
					// exactly the elapsed game ticks. Clamped so `m_duration - 15` cannot overflow; for an (almost)
					// permanent effect near INT_MAX the decrement is then 15 instead of the elapsed ticks.
					CPersistantEffectDamageLayout *const pDamage = reinterpret_cast<CPersistantEffectDamageLayout*>(pEffect);
					const long long nAdjusted = static_cast<long long>(pDamage->m_duration) + ENGINE_TICKS_PER_SECOND - nElapsed;
					pDamage->m_duration = static_cast<int>(std::clamp(nAdjusted,
						static_cast<long long>(INT_MIN) + ENGINE_TICKS_PER_SECOND, static_cast<long long>(INT_MAX)));
					nEffectDelta = ENGINE_TICKS_PER_SECOND;
				}
				else {
					// No boundary since the sprite's previous update, so nElapsed < 15 (every effect in the list was
					// accounted at that update or created since). The min() only guards that invariant: a delta of 15
					// or more would process a second.
					nEffectDelta = static_cast<int>((std::min)(nElapsed, ENGINE_TICKS_PER_SECOND - 1));
				}
			}

			pEffect->virtual_AIUpdate(pSprite, nEffectDelta);

			if (bNeutral) {

				pEffect->m_counter = static_cast<int>(nNow); // Accounted up to now, also after a CompressTime() update

				// Poison / disease / regeneration reset m_periodCounter when it reaches m_period ("every m_period
				// seconds" modes); op272's AIUpdate() does not. At normal speed that never matters, because the list
				// is rebuilt (m_periodCounter re-derived from game time) between two of its seconds. A slowed sprite
				// gets two neutral seconds per rebuild, so mirror the reset to fire once per m_period seconds.
				if (pEffect->m_period > 0 && pEffect->m_periodCounter >= pEffect->m_period) {
					pEffect->m_periodCounter = 0;
				}
			}

			if (pEffect->m_deleted == 0 && pEffect->m_done == 0) {
				continue;
			}
		}

		pList->RemoveAt(pPosition);
		deletePersistantEffect(pEffect);
	}

	++pList->m_nCounter;
}

// Replaces ProcessEffectList()'s call to CPersistantEffectListRegenerated::AIUpdate() (vanilla nDelta: 1)
void EEex::Opcode_Hook_ProcessEffectList_AIUpdatePersistantEffects(CPersistantEffectListRegenerated* pList, CGameSprite* pSprite, int nDelta) {
	STUTTER_LOG_START(void, "EEex::Opcode_Hook_ProcessEffectList_AIUpdatePersistantEffects")
	updateRegeneratedPersistantEffects(pList, pSprite, nDelta, false);
	STUTTER_LOG_END
}

// Replaces HandlePersistantEffects()'s call to CPersistantEffectListRegenerated::AIUpdate() (CompressTime(): nDelta is
// the compressed time, processed the vanilla way for every effect)
void EEex::Opcode_Hook_HandlePersistantEffects_AIUpdatePersistantEffects(CPersistantEffectListRegenerated* pList, CGameSprite* pSprite, int nDelta) {
	STUTTER_LOG_START(void, "EEex::Opcode_Hook_HandlePersistantEffects_AIUpdatePersistantEffects")
	updateRegeneratedPersistantEffects(pList, pSprite, nDelta, true);
	STUTTER_LOG_END
}

static bool hasNeutralContingency(const CContingencyList& list) {
	for (auto pNode = list.m_pNodeHead; pNode != nullptr; pNode = pNode->pNext) {
		if (isNeutralTimingEffect(&pNode->data->m_parentEffect)) {
			return true;
		}
	}
	return false;
}

// Replaces CGameSprite::ContingencyCheck() (called once per CGameSprite::ProcessAI(); 14 instructions, validated in full
// by EEex_Opcode_Patch.lua):
//
//     if (m_worldTime.m_active && this->m_nLastContingencyCheck > 0) --this->m_nLastContingencyCheck;
//     else m_derivedStats.m_cContingencyList.Process(this);
//
// That vanilla pass only evaluates vanilla contingencies (EEex::Opcode_Hook_ContingencyList_ShouldProcess()). Then, when
// the neutral schedule is due, a second pass evaluates only the neutral ones. Process()'s gate is opened for it by
// zeroing m_nLastContingencyCheck, and the vanilla countdown is restored afterwards. When the engine passes its gate it
// writes its reset value (100) there: that tells the pass really ran (it bails in some game states, and is then retried
// on the next update like vanilla's), and gives the neutral interval: reset value + 1 game ticks, which is vanilla's
// cadence at normal speed (the reset value's decrements plus the processing update, at one AI update per game tick).
void EEex::Opcode_Hook_ContingencyCheck(CGameSprite* pSprite) {

	STUTTER_LOG_START(void, "EEex::Opcode_Hook_ContingencyCheck")

	CContingencyList& contingencyList = pSprite->m_derivedStats.m_cContingencyList;

	// Vanilla CGameSprite::ContingencyCheck()
	if ((*p_g_pBaldurChitin)->m_pObjectGame->m_worldTime.m_active != 0 && pSprite->m_nLastContingencyCheck > 0) {
		--pSprite->m_nLastContingencyCheck;
	}
	else {
		contingencyList.Process(pSprite);
	}

	// Neutral pass
	if (!hasNeutralContingency(contingencyList)) {
		return;
	}

	ExSpriteData& exData = exSpriteDataMap[pSprite];
	const uint nNow = getGameTime();

	if (exData.lastNeutralContingencyPassTick.has_value()) {
		const uint nLast = *exData.lastNeutralContingencyPassTick;
		if (nNow >= nLast && nNow - nLast < exData.neutralContingencyPassInterval) {
			return; // Not due yet (a game time going backwards, e.g. after a reload, makes it due)
		}
	}

	const int nVanillaCountdown = pSprite->m_nLastContingencyCheck;
	const CContingencyList *const pPreviousPassList = neutralContingencyPassList;

	pSprite->m_nLastContingencyCheck = 0;           // Open Process()'s gate for this pass only
	neutralContingencyPassList = &contingencyList; // Only neutral contingencies are evaluated in it
	contingencyList.Process(pSprite);
	neutralContingencyPassList = pPreviousPassList;

	const int nResetValue = pSprite->m_nLastContingencyCheck;
	pSprite->m_nLastContingencyCheck = nVanillaCountdown;

	if (nResetValue > 0) {
		// The pass ran: schedule the next one
		exData.lastNeutralContingencyPassTick = nNow;
		exData.neutralContingencyPassInterval = static_cast<uint>(nResetValue) + 1;
	}

	STUTTER_LOG_END
}

// Called by CContingencyList::Process() for every contingency whose trigger is a status trigger, right before it is
// evaluated. Vanilla passes evaluate vanilla contingencies, the neutral pass (EEex::Opcode_Hook_ContingencyCheck())
// evaluates neutral ones. Event triggers (CContingencyList::ProcessTrigger()) are not affected.
//
// Return:
//     false => Skip this contingency in this pass
//     true  => Evaluate it (vanilla behavior)
bool EEex::Opcode_Hook_ContingencyList_ShouldProcess(CContingencyList* pList, CContingency* pContingency) {

	STUTTER_LOG_START(bool, "EEex::Opcode_Hook_ContingencyList_ShouldProcess")

	return isNeutralTimingEffect(&pContingency->m_parentEffect) == (pList == neutralContingencyPassList);

	STUTTER_LOG_END
}

//--------------------------------------------------------//
// op101 - Allow saving throw BIT23 to bypass opcode #101 //
//--------------------------------------------------------//

bool EEex::Opcode_Hook_Op101_ShouldEffectBypassImmunity(CGameEffect* pEffect) {

	STUTTER_LOG_START(bool, "EEex::Opcode_Hook_Op101_ShouldEffectBypassImmunity")

	return (pEffect->m_savingThrow & 0x800000) != 0;

	STUTTER_LOG_END
}

//-------//
// op248 //
//-------//

void EEex::Opcode_Hook_OnOp248AddTail(CGameEffect* pOp248, CGameEffect* pEffect) {

	STUTTER_LOG_START(void, "EEex::Opcode_Hook_OnOp248AddTail")

	if ((pOp248->m_special & 1) != 0) {
		exEffectInfoMap[pEffect].bypassOp120 = true;
	}

	STUTTER_LOG_END
}

//-------//
// op249 //
//-------//

void EEex::Opcode_Hook_OnOp249AddTail(CGameEffect* pOp249, CGameEffect* pEffect) {

	STUTTER_LOG_START(void, "EEex::Opcode_Hook_OnOp249AddTail")

	if ((pOp249->m_special & 1) != 0) {
		exEffectInfoMap[pEffect].bypassOp120 = true;
	}

	STUTTER_LOG_END
}

//-------//
// op280 //
//-------//

void EEex::Opcode_Hook_Op280_BeforeApplyEffect(CGameEffect* pEffect, CGameSprite* pSprite) {

	STUTTER_LOG_START(void, "EEex::Opcode_Hook_Op280_BeforeApplyEffect")

	ExStatData& exStatData = exStatDataMap[&pSprite->m_derivedStats];
	exStatData.forcedWildSurgeNumber = pEffect->m_effectAmount;
	exStatData.suppressWildSurgeVisuals = pEffect->m_special != 0;

	STUTTER_LOG_END
}

// Return:
//      0 => Don't override wild surge number
//     !0 => Override wild surge number
int EEex::Opcode_Hook_Op280_GetForcedWildSurgeNumber(CGameSprite* pSprite) {

	STUTTER_LOG_START(int, "EEex::Opcode_Hook_Op280_GetForcedWildSurgeNumber")

	return exStatDataMap[&pSprite->m_derivedStats].forcedWildSurgeNumber;

	STUTTER_LOG_END
}

// Return:
//     false => Don't suppress wild surge feedback string and visuals
//     true  => Suppress wild surge feedback string and visuals
bool EEex::Opcode_Hook_Op280_ShouldSuppressWildSurgeVisuals(CGameSprite* pSprite) {

	STUTTER_LOG_START(bool, "EEex::Opcode_Hook_Op280_ShouldSuppressWildSurgeVisuals")

	return exStatDataMap[&pSprite->m_derivedStats].suppressWildSurgeVisuals;

	STUTTER_LOG_END
}

//-------//
// op319 //
//-------//

bool EEex::Opcode_Hook_Op319_IsInverted(CGameEffect* pEffect) {
	return pEffect->m_spellLevel != 1 && pEffect->m_spellLevel != 3;
}

int CGameEffectUsability::Override_CheckUsability(CGameSprite* pSprite) {

	const CAIObjectType* pAIType = pSprite->virtual_GetAIType();
	bool match = false;

	if (this->m_spellLevel == 2 || this->m_spellLevel == 3) {
		// New SPLPROT modes
		CRuleTables *const pRuleTables = &(*p_g_pBaldurChitin)->m_pObjectGame->m_ruleTables;
		match = pRuleTables->IsProtectedFromSpell(this->m_dWFlags, pSprite, pSprite, this->m_effectAmount);
	}
	else {
		switch (this->m_dWFlags) {
			case 2: {
				match = pAIType->m_EnemyAlly == this->m_effectAmount;
				break;
			}
			case 3: {
				match = pAIType->m_General == this->m_effectAmount;
				break;
			}
			case 4: {
				match = pAIType->m_Race == this->m_effectAmount;
				break;
			}
			case 5: {
				match = pAIType->m_Class == this->m_effectAmount;
				break;
			}
			case 6: {
				match = pAIType->m_Specifics == this->m_effectAmount;
				break;
			}
			case 7: {
				match = pAIType->m_Gender == this->m_effectAmount;
				break;
			}
			case 8: {
				match = pAIType->m_Alignment == this->m_effectAmount;
				break;
			}
			case 9: {
				const uint32_t nKit = static_cast<uint32_t>(pSprite->m_baseStats.m_mageSpecUpperWord) << 16 | pSprite->m_baseStats.m_mageSpecialization;
				match = nKit == this->m_effectAmount;
				break;
			}
			case 10: {
				match = pSprite->m_baseStats.m_name == this->m_effectAmount;
				break;
			}
			case 11: {
				char scriptNameStr[33]; strncpy_s(scriptNameStr, pSprite->m_scriptName, 32);
				char resStr[9]; this->m_res.toNullTerminatedStr(resStr);
				#pragma warning(disable:6054) // scriptNameStr is always null terminated by strncpy_s
				match = _mbsicmp(reinterpret_cast<unsigned char*>(scriptNameStr), reinterpret_cast<unsigned char*>(resStr)) == 0;
				#pragma warning(default:6054)
				break;
			}
		}
	}

	return match ^ EEex::Opcode_Hook_Op319_IsInverted(this);
}

//-------//
// op342 //
//-------//

void EEex::Opcode_Hook_Op342_OnUnhandledParam2(CGameEffect* pEffect, CGameSprite* pSprite) {

	if (pEffect->m_dWFlags == 5) { // Override combat_round_* in animation INI

		const int nCombatRoundSlot = pEffect->m_effectAmount;

		if (nCombatRoundSlot < 0 || nCombatRoundSlot > 4) {
			// Invalid combat round slot
			pEffect->m_done = true;
			return;
		}

		ExSpriteData& exData = exSpriteDataMap[pSprite];
		exData.combatRoundsOverride[nCombatRoundSlot]->SetResRef(&pEffect->m_res, true, true);
		pSprite->m_animation.m_overrides |= (0x4 << (nCombatRoundSlot + 1));
	}
}

//-----------//
// New op400 //
//-----------//

int EEex::Opcode_Hook_SetTemporaryAIScript_ApplyEffect(CGameEffect* pEffect, CGameSprite* pSprite) {

	STUTTER_LOG_START(int, "EEex::Opcode_Hook_SetTemporaryAIScript_ApplyEffect")

	if (pEffect->m_firstCall == 0) {
		return 1;
	}

	const int param2 = pEffect->m_dWFlags;
	if (param2 < 0 || param2 > 7 || param2 == 3) {
		// Engine fails to call OnRemove() if an effect was applied with immediateResolve = 1
		// and it immediately returns from ApplyEffect() with m_done = 1
		pEffect->m_done = 1;
		return 1;
	}

	pEffect->m_firstCall = 0;

	if (CAIScript *const pExistingScript = getScriptLevel(pSprite, param2);
		pExistingScript != nullptr)
	{
		pEffect->m_effectAmount2 = exScriptDataMap[pExistingScript].bPlayerScript;
		pEffect->m_res2 = pExistingScript->cResRef;
	}
	else {
		pEffect->m_res2 = "";
	}

	CAIScript *const pNewScript = pEffect->m_res.m_resRef[0] != '\0'
		? newEngineObj<CAIScript>(pEffect->m_res, 0)
		: nullptr;

	pSprite->virtual_SetScript(param2, pNewScript);
	return 1;

	STUTTER_LOG_END
}

void EEex::Opcode_Hook_SetTemporaryAIScript_OnRemove(CGameEffect* pEffect, CGameSprite* pSprite) {

	STUTTER_LOG_START(void, "EEex::Opcode_Hook_SetTemporaryAIScript_OnRemove")

	if (pEffect->m_firstCall == 0) {

		CAIScript *const pScript = pEffect->m_res2.m_resRef[0] != '\0'
			? newEngineObj<CAIScript>(pEffect->m_res2, pEffect->m_effectAmount2)
			: nullptr;

		pSprite->virtual_SetScript(pEffect->m_dWFlags, pScript);
	}

	STUTTER_LOG_END
}

//-----------//
// New op401 //
//-----------//

int EEex::Opcode_Hook_SetExtendedStat_ApplyEffect(CGameEffect* pEffect, CGameSprite* pSprite) {

	STUTTER_LOG_START(int, "EEex::Opcode_Hook_SetExtendedStat_ApplyEffect")

	int param1 = pEffect->m_effectAmount;
	int modType = pEffect->m_dWFlags;
	int exStatId = pEffect->m_special;

	ExStatInfo* exStatInfo;
	if (auto exStatInfoPair = exStatInfoMap.find(exStatId); exStatInfoPair == exStatInfoMap.end()) {
		FPrint("[!][EEex.dll] op401 (SetExtendedStat) - Invalid special (extended stat id) value: %d\n", exStatId);
		return 1;
	}
	else {
		exStatInfo = &exStatInfoPair->second;
	}

	auto& exStatValues = exStatDataMap[&pSprite->m_derivedStats].exStatValues;
	int newVal;

	switch (modType) {
		case 0:
			newVal = clampedSum(exStatValues[exStatId], param1);
			break;
		case 1:
			newVal = param1;
			break;
		case 2:
			newVal = clampedPercent(exStatValues[exStatId], param1);
			break;
		default:
			FPrint("[!][EEex.dll] op401 (SetExtendedStat) - Invalid param2 (modification type) value: %d\n", modType);
			return 1;
	}

	exStatValues[exStatId] = clamp(newVal, exStatInfo->min, exStatInfo->max);
	return 1;

	STUTTER_LOG_END
}

//-----------//
// New op403 //
//-----------//

int EEex::Opcode_Hook_ScreenEffects_ApplyEffect(CGameEffect* pEffect, CGameSprite* pSprite) {

	STUTTER_LOG_START(int, "EEex::Opcode_Hook_ScreenEffects_ApplyEffect")

	exStatDataMap[&pSprite->m_derivedStats].screenEffects.emplace_back(pEffect);
	return 1;

	STUTTER_LOG_END
}

void EEex::Opcode_Hook_ScreenEffects_OnRemove(CGameEffect* pEffect, CGameSprite* pSprite) {

	STUTTER_LOG_START(void, "EEex::Opcode_Hook_ScreenEffects_OnRemove")

	// The op403 effect is about to be destroyed - remove its cached values
	removeCachedEffect(pSprite->m_derivedStats, &ExStatData::screenEffects, pEffect);
	removeCachedEffect(pSprite->m_tempStats,    &ExStatData::screenEffects, pEffect);
	removeCachedEffect(pSprite->m_bonusStats,   &ExStatData::screenEffects, pEffect);

	STUTTER_LOG_END
}

//-----------//
// New op404 //
//-----------//

int EEex::Opcode_Hook_OverrideButtonType_ApplyEffect(CGameEffect* pEffect, CGameSprite* pSprite) {

	STUTTER_LOG_START(int, "EEex::Opcode_Hook_OverrideButtonType_ApplyEffect")

	exStatDataMap[&pSprite->m_derivedStats].buttonTypeOverrides.emplace_back(pEffect->m_effectAmount, pEffect->m_dWFlags);
	return 1;

	STUTTER_LOG_END
}

//-----------//
// New op405 //
//-----------//

int EEex::Opcode_Hook_OverrideButtonIndex_ApplyEffect(CGameEffect* pEffect, CGameSprite* pSprite) {

	STUTTER_LOG_START(int, "EEex::Opcode_Hook_OverrideButtonIndex_ApplyEffect")

	exStatDataMap[&pSprite->m_derivedStats].buttonIndexOverrides.emplace_back(pEffect->m_effectAmount, pEffect->m_dWFlags, pEffect->m_special);
	return 1;

	STUTTER_LOG_END
}

//-----------//
// New op408 //
//-----------//

int EEex::Opcode_Hook_ProjectileMutator_ApplyEffect(CGameEffect* pEffect, CGameSprite* pSprite) {

	STUTTER_LOG_START(int, "EEex::Opcode_Hook_ProjectileMutator_ApplyEffect")

	exStatDataMap[&pSprite->m_derivedStats].projectileMutatorEffects.emplace_back(pEffect);
	return 1;

	STUTTER_LOG_END
}

void EEex::Opcode_Hook_ProjectileMutator_OnRemove(CGameEffect* pEffect, CGameSprite* pSprite) {

	STUTTER_LOG_START(void, "EEex::Opcode_Hook_ProjectileMutator_OnRemove")

	// The op408 effect is about to be destroyed - remove its cached values
	removeCachedEffect(pSprite->m_derivedStats, &ExStatData::projectileMutatorEffects, pEffect);
	removeCachedEffect(pSprite->m_tempStats,    &ExStatData::projectileMutatorEffects, pEffect);
	removeCachedEffect(pSprite->m_bonusStats,   &ExStatData::projectileMutatorEffects, pEffect);

	STUTTER_LOG_END
}

//-----------------//
// START New op409 //
//-----------------//

int EEex::Opcode_Hook_EnableActionListener_ApplyEffect(CGameEffect* pEffect, CGameSprite* pSprite) {

	STUTTER_LOG_START(int, "EEex::Opcode_Hook_EnableActionListener_ApplyEffect")

	EnabledActionListenerData& data = exStatDataMap[&pSprite->m_derivedStats].enableActionListenerEffects.emplace_back();
	pEffect->m_res.toNullTerminatedStr(data.funcName);
	data.pEffect = pEffect;
	return 1;

	STUTTER_LOG_END
}

void EEex::Opcode_Hook_EnableActionListener_OnRemove(CGameEffect* pEffect, CGameSprite* pSprite) {

	STUTTER_LOG_START(void, "EEex::Opcode_Hook_EnableActionListener_OnRemove")

	// The op409 effect is about to be destroyed - remove its cached values
	const auto compare = [&](const EnabledActionListenerData& data) -> bool { return data.pEffect == pEffect; };
	removeCachedEffect<EnabledActionListenerData>(pSprite->m_derivedStats, &ExStatData::enableActionListenerEffects, compare);
	removeCachedEffect<EnabledActionListenerData>(pSprite->m_tempStats,    &ExStatData::enableActionListenerEffects, compare);
	removeCachedEffect<EnabledActionListenerData>(pSprite->m_bonusStats,   &ExStatData::enableActionListenerEffects, compare);

	STUTTER_LOG_END
}

//---------------//
// END New op409 //
//---------------//

int EEex::Opcode_Hook_ApplySpell_ShouldFlipSplprotSourceAndTarget(CGameEffect* pEffect) {

	STUTTER_LOG_START(int, "EEex::Opcode_Hook_ApplySpell_ShouldFlipSplprotSourceAndTarget")

	return (pEffect->m_special & 2) != 0;

	STUTTER_LOG_END
}

int EEex::Opcode_Hook_OnCheckAdd(CGameEffect* pEffect, CGameSprite* pSprite) {

	STUTTER_LOG_START(int, "EEex::Opcode_Hook_OnCheckAdd")

	auto& screenEffects = exStatDataMap[pSprite->GetActiveStats()].screenEffects;

	if (screenEffects.empty()) {
		return 0;
	}

	lua_State *const L = luaState();
	tolua_pushusertype(L, pEffect, "CGameEffect");                   // 1 [ ..., pEffectUD ]
	tolua_pushusertype(L, pSprite, "CGameSprite");                   // 2 [ ..., pEffectUD, pSpriteUD ]
	int foundImmunity = 0;

	for (CGameEffect* pScreenEffect : screenEffects) {

		char immunityFunc[9];
		pScreenEffect->m_res.toNullTerminatedStr(immunityFunc);
		lua_getglobal(L, immunityFunc);                              // 3 [ ..., pEffectUD, pSpriteUD, _G[immunityFunc] ]

		if (lua_isfunction(L, -1)) {

			if (luaCallProtected(L, 3, 1, [&](int base) {
																	 // 3 [ ..., pEffectUD, pSpriteUD, _G[immunityFunc], ... ]
				lua_pushvalue(L, base);                              // 4 [ ..., pEffectUD, pSpriteUD, _G[immunityFunc], ..., _G[immunityFunc] ]
				tolua_pushusertype(L, pScreenEffect, "CGameEffect"); // 5 [ ..., pEffectUD, pSpriteUD, _G[immunityFunc], ..., _G[immunityFunc], pScreenEffectUD ]
				lua_pushvalue(L, base - 2);                          // 6 [ ..., pEffectUD, pSpriteUD, _G[immunityFunc], ..., _G[immunityFunc], pScreenEffectUD, pEffectUD ]
				lua_pushvalue(L, base - 1);                          // 7 [ ..., pEffectUD, pSpriteUD, _G[immunityFunc], ..., _G[immunityFunc], pScreenEffectUD, pEffectUD, pSpriteUD ]
			}))
			{
																	 // 4 [ ..., pEffectUD, pSpriteUD, _G[immunityFunc], retVal ]
				int nRetType = lua_type(L, -1);
				if (nRetType == LUA_TNIL) {
					// Treat nil as false
				}
				else if (nRetType == LUA_TBOOLEAN) {
					if (lua_toboolean(L, -1)) {
						foundImmunity = 1;
						lua_pop(L, 2);                               // 2 [ ..., pEffectUD, pSpriteUD ]
						break;
					}
				}
				else {
					FPrint("[!][EEex.dll] op403 (ScreenEffects) - immunityFunc \"%s\" returned invalid type\n", immunityFunc);
				}

				lua_pop(L, 2);                                       // 2 [ ..., pEffectUD, pSpriteUD ]
			}
		}
		else {
			FPrint("[!][EEex.dll] op403 (ScreenEffects) - immunityFunc \"%s\" has invalid type\n", immunityFunc);
			lua_pop(L, 1);                                           // 2 [ ..., pEffectUD, pSpriteUD ]
		}
	}

	lua_pop(L, 2);                                                   // 0 [ ... ]
	return foundImmunity;

	STUTTER_LOG_END
}

void EEex::Opcode_Hook_OnCopy(CGameEffect* pSrcEffect, CGameEffect* pDstEffect) {

	STUTTER_LOG_START(void, "EEex::Opcode_Hook_OnCopy")

	exEffectInfoMap[pDstEffect] = exEffectInfoMap[pSrcEffect];

	STUTTER_LOG_END
}

void EEex::Opcode_Hook_OnDestruct(CGameEffect* pEffect) {

	STUTTER_LOG_START(void, "EEex::Opcode_Hook_OnDestruct")

	exEffectInfoMap.erase(pEffect);

	STUTTER_LOG_END
}

void EEex::Opcode_Hook_AfterListsResolved(CGameSprite* pSprite) {

	STUTTER_LOG_START(void, "EEex::Opcode_Hook_AfterListsResolved")

	ExSpriteData& exData = exSpriteDataMap[pSprite];
	CDerivedStats& stats = *pSprite->GetActiveStats();
	lua_State *const L = luaState();

	if (EEex::Opcode_LuaHook_DeferredAfterListsResolved_Enabled) {
		// The engine can resolve the same sprite's effect lists many times in a
		// tick. Defer opt-in Lua listeners to the sprite's real AI pass, where
		// this bit is consumed and collapsed to one Lua call.
		exData.deferredAfterListsResolvedPending = true;
	}

	if
	(
		stats.m_disableSpells != exData.oldDisableSpells
		||
		!std::equal(
			std::begin(stats.m_disabledSpellTypes.data),
			std::end(stats.m_disabledSpellTypes.data),
			std::begin(exData.oldDisabledSpellTypes.data)
		)
	)
	{
		exData.oldDisableSpells = stats.m_disableSpells;
		std::copy_n(stats.m_disabledSpellTypes.data, 3, exData.oldDisabledSpellTypes.data);

		luaCallProtected(L, 1, 0, [&](int _) {
			lua_getglobal(L, "EEex_Sprite_LuaHook_OnSpellDisableStateChanged"); // 1 [ ..., EEex_Sprite_LuaHook_SpellDisableStateChanged ]
			tolua_pushusertype(L, pSprite, "CGameSprite");                      // 2 [ ..., EEex_Sprite_LuaHook_SpellDisableStateChanged, pSpriteUD ]
		});
	}

	if (!EEex::Opcode_LuaHook_AfterListsResolved_Enabled) {
		return;
	}

	luaCallProtected(L, 1, 0, [&](int _) {
		lua_getglobal(L, "EEex_Opcode_LuaHook_AfterListsResolved"); // 1 [ ..., EEex_Opcode_LuaHook_AfterListsResolved ]
		tolua_pushusertype(L, pSprite, "CGameSprite");              // 2 [ ..., EEex_Opcode_LuaHook_AfterListsResolved, pSpriteUD ]
	});

	STUTTER_LOG_END
}

void EEex::Opcode_Hook_FlushDeferredAfterListsResolved(CGameSprite* pSprite) {

	STUTTER_LOG_START(void, "EEex::Opcode_Hook_FlushDeferredAfterListsResolved")

	if (!EEex::Opcode_LuaHook_DeferredAfterListsResolved_Enabled) {
		return;
	}

	auto itr = exSpriteDataMap.find(pSprite);
	if (itr == exSpriteDataMap.end()) {
		return;
	}

	ExSpriteData& exData = itr->second;
	if (!exData.deferredAfterListsResolvedPending) {
		return;
	}

	// Clear before entering Lua. If the callback causes another list
	// resolution, the new pending bit survives for the next ProcessAI() pass.
	exData.deferredAfterListsResolvedPending = false;

	lua_State *const L = luaState();
	luaCallProtected(L, 1, 0, [&](int _) {
		lua_getglobal(L, "EEex_Opcode_LuaHook_DeferredAfterListsResolved"); // 1 [ ..., EEex_Opcode_LuaHook_DeferredAfterListsResolved ]
		tolua_pushusertype(L, pSprite, "CGameSprite");                      // 2 [ ..., EEex_Opcode_LuaHook_DeferredAfterListsResolved, pSpriteUD ]
	});

	STUTTER_LOG_END
}

////////////
// Sprite //
////////////

void EEex::Sprite_Hook_OnConstruct(CGameSprite* pSprite) {

	STUTTER_LOG_START(void, "EEex::Sprite_Hook_OnConstruct")

	exSpriteDataMap.try_emplace(pSprite);

	STUTTER_LOG_END
}

void EEex::Sprite_Hook_OnDestruct(CGameSprite* pSprite) {

	STUTTER_LOG_START(void, "EEex::Sprite_Hook_OnDestruct")

	if (auto itr = exSpriteDataMap.find(pSprite); itr != exSpriteDataMap.end()) {
		ExSpriteData& exData = itr->second;
		if (exData.uuid != 0) {
			//FPrint("Erased UUID %llu association\n", exData.uuid);
			exUUIDDataMap.erase(exData.uuid);
		}
		exSpriteDataMap.erase(itr);
	}

	STUTTER_LOG_END
}

void updateUUIDLocal(CGameSprite* pSprite, ExSpriteData& exData) {

	CVariableHash *const pLocalVariables = pSprite->m_pLocalVariables;
	CVariable *const pVariable = pLocalVariables->FindKey(EngineVal<CString, false>{"EEEX_UUID"});

	if (pVariable == nullptr) {
		EngineVal<CVariable> variable;
		variable->m_name.set("EEEX_UUID");
		variable->m_intValue = static_cast<int>(exData.uuid);
		variable->m_dWValue = static_cast<unsigned int>(exData.uuid >> 32);
		pLocalVariables->AddKey(variable);
	}
	else {
		pVariable->m_intValue = static_cast<int>(exData.uuid);
		pVariable->m_dWValue = static_cast<unsigned int>(exData.uuid >> 32);
	}
}

void EEex::Sprite_Hook_OnAfterEffectListUnmarshalled(CGameSprite* pSprite) {

	STUTTER_LOG_START(void, "EEex::Sprite_Hook_OnAfterEffectListUnmarshalled")

	if (EEex::bNoUUID) {
		return;
	}

	ExSpriteData& exData = exSpriteDataMap[pSprite];

	if (exData.uuid == 0) {
		exData.uuid = ++nextUUID;
		//FPrint("Generated UUID for %s: %llu\n", pSprite->GetName(true)->m_pchData, exData.uuid);
		updateNextUUIDLocal();
	}
	else {
		//FPrint("Using existing UUID for %s: %llu\n", pSprite->GetName(true)->m_pchData, exData.uuid);
	}

	ExUUIDData& exUUIDData = exUUIDDataMap[exData.uuid];

	exUUIDData.pSprite = pSprite;
	updateUUIDLocal(pSprite, exData);

	lua_State *const L = *p_g_lua;
	luaCallProtected(L, 1, 0, [&](int _) {
		lua_getglobal(L, "EEex_Sprite_LuaHook_OnAfterEffectListUnmarshalled"); // 1 [ ..., EEex_Sprite_LuaHook_OnAfterEffectListUnmarshalled ]
		tolua_pushusertype(L, pSprite, "CGameSprite");                         // 2 [ ..., EEex_Sprite_LuaHook_OnAfterEffectListUnmarshalled, pSpriteUD ]
	});

	STUTTER_LOG_END
}

void EEex::Sprite_Hook_OnBeforeEffectListMarshalled(CGameSprite* pSprite) {

	STUTTER_LOG_START(void, "EEex::Sprite_Hook_OnBeforeEffectListMarshalled")

	if (!EEex::bNoUUID && !EEex::bStripUUID) {
		return;
	}

	CGameEffectList *const pEffectList = &pSprite->m_timedEffectList;

	for (auto* pNode = pEffectList->m_pNodeHead; pNode != nullptr;) {

		auto *const pNext = pNode->pNext;
		CGameEffect* pEffect = pNode->data;

		if (pEffect->m_effectId == 187 && strncmp(pEffect->m_scriptName.data, "EEEX_UUID", 32) == 0) {
			pEffectList->RemoveAt(pNode);
			pEffect->virtual_OnRemove(pSprite);
			pEffect->virtual_Destruct(1);
		}

		pNode = pNext;
	}

	STUTTER_LOG_END
}

static bool checkBlockWeaponHit(CGameSprite* pAttackingSprite, CGameSprite* pTargetSprite, CItem* pWeapon, Item_ability_st* pWeaponAbility) {

	bool bBlock = false;

	if (EEex::Sprite_LuaHook_CheckBlockWeaponHit_Enabled) {

		lua_State *const L = luaState();
		const bool bCallSuccess = luaCallProtected(L, 4, 1, [&](int) {
			lua_getglobal(L, "EEex_Sprite_LuaHook_CheckBlockWeaponHit");
			tolua_pushusertype(L, pAttackingSprite, "CGameSprite"     );
			tolua_pushusertype(L, pTargetSprite,    "CGameSprite"     );
			tolua_pushusertype(L, pWeapon,          "CItem"           );
			tolua_pushusertype(L, pWeaponAbility,   "Item_ability_st" );
		});

		if (!bCallSuccess) {
			return false;
		}

		bBlock = lua_toboolean(L, -1);
		lua_pop(L, 1);
	}

	return bBlock;
}

bool EEex::Sprite_Hook_OnCheckBlockWeaponHit(
	CGameSprite* pAttackingSprite, CGameSprite* pTargetSprite, CItem* pWeapon, Item_ability_st* pWeaponAbility)
{
	return checkBlockWeaponHit(pAttackingSprite, pTargetSprite, pWeapon, pWeaponAbility);
}

static byte getAttackFrameTypeReimplementation(CVidBitmap* aBitmaps, byte numAttacks, byte speedFactor, byte combatFrame) {

	if (numAttacks <= 5 && speedFactor <= 10) {

		if (combatFrame > 100) {
			return 15;
		}

		return aBitmaps[numAttacks - 1].GetPixelValue(combatFrame, speedFactor);
	}

	return 0;
}

byte EEex::Sprite_Hook_OnGetAttackFrameType(CGameSprite* pSprite, byte numAttacks) {

	const CGameAnimation *const pAnimation = &pSprite->m_animation;
	const byte nSpeedFactor = static_cast<byte>(pSprite->m_speedFactor);
	const byte nAttackFrame = static_cast<byte>(pSprite->m_attackFrame);

	if ((pAnimation->m_overrides & (0x4 << numAttacks)) != 0) { // Override combat_round_* in animation INI

		// Passing `combatRoundsOverride` as a raw `CVidBitmap` array requires that the `EngineVal` wrapper isn't adding any fields
		static_assert(sizeof(EngineVal<CVidBitmap>) == sizeof(CVidBitmap));

		ExSpriteData& exData = exSpriteDataMap[pSprite];
		return getAttackFrameTypeReimplementation(&**exData.combatRoundsOverride, numAttacks, nSpeedFactor, nAttackFrame);
	}

	return pAnimation->m_animation->virtual_GetAttackFrameType(numAttacks, nSpeedFactor, nAttackFrame);
}

CGameEffectDamage* CGameSprite::Override_Damage(
	CItem* curWeaponIn, CItem* pLauncher, int curAttackNum, int criticalDamage,
	CAIObjectType* type, short facing, short myFacing, CGameSprite* target, int lastSwing)
{
	Item_ability_st *const pAbility = curWeaponIn->GetAbility(curAttackNum);
	CGameEffectDamage *const pEffect = this->Damage(curWeaponIn, pLauncher, curAttackNum, criticalDamage, type, facing, myFacing, target, lastSwing);

	CItem *const pLeftHandItem = this->m_equipment.m_items[9];
	const bool isLeftHand = lastSwing && pLeftHandItem != nullptr && pLeftHandItem->pRes->pHeader->itemType != 12;

	lua_State *const L = luaState();
	luaCallProtected(L, 1, 0, [&](int) {
		lua_getglobal(L, "EEex_Sprite_LuaHook_AlterBaseWeaponDamage");
		lua_newtable(L);
		setImmediateTableUsertype(L, "ability",    pAbility,                   "Item_ability_st" );
		setImmediateTableUsertype(L, "attacker",   this,                       "CGameSprite"     );
		setImmediateTableUsertype(L, "effect",     pEffect,                    "CGameEffect"     );
		setImmediateTableBool(L,     "isCritical", criticalDamage                                );
		setImmediateTableBool(L,     "isLeftHand", isLeftHand                                    );
		setImmediateTableUsertype(L, "launcher",   pLauncher,                  "CItem"           );
		setImmediateTableInt(L,      "attackRoll", EEex::CGameSprite_Hit_Roll                    );
		setImmediateTableUsertype(L, "target",     target,                     "CGameSprite"     );
		setImmediateTableUsertype(L, "weapon",     curWeaponIn,                "CItem"           );
	});

	return pEffect;
}

void CGameEffectList::Override_Unmarshal(byte* pData, uint nSize, CGameSprite* pSprite, byte version) {

	if (version == 0) {

		const uint nNumEffects = nSize / sizeof(Item_effect_st);
		const CPoint dummyPoint { -1, -1 };

		for (uint i = 0; i < nNumEffects; ++i) {

			CGameEffect *const pEffect = CGameEffect::DecodeEffect(
				reinterpret_cast<Item_effect_st*>(pData + i * sizeof(Item_effect_st)),
				&dummyPoint,
				-1,
				&dummyPoint,
				-1
			);

			this->AddTail(pEffect);

			if (pSprite != nullptr) {
				pEffect->virtual_OnLoad(pSprite);
			}
		}
	}
	else {

		const uint nNumEffects = nSize / sizeof(CGameEffectBase);
		lua_State *const L = *p_g_lua;

		for (uint i = 0; i < nNumEffects; ++i) {

			CGameEffectBase *const pEffectBase = reinterpret_cast<CGameEffectBase*>(pData + i * sizeof(CGameEffectBase));

			if (memcmp(&pEffectBase->m_version, "X-BIV1.0", 8) == 0) { // Is this effect the start of EEex's binary data?

				// Call out to Lua to parse it
				if (luaCallProtected(L, 2, 1, [&](int) {
					lua_getglobal(L, "EEex_Sprite_LuaHook_ReadExtraEffectListUnmarshal"); // 1 [ ..., EEex_Sprite_LuaHook_ReadExtraEffectListUnmarshal ]
					tolua_pushusertype(L, pSprite, "CGameSprite");                        // 2 [ ..., EEex_Sprite_LuaHook_ReadExtraEffectListUnmarshal, pSpriteUD ]
					lua_pushinteger(L, reinterpret_cast<uintptr_t>(pEffectBase));         // 3 [ ..., EEex_Sprite_LuaHook_ReadExtraEffectListUnmarshal, pSpriteUD, pEffectBase ]
				})) {
					// The Lua call returns how many effects were binary data
					// Skipping one less because of the for loop increment
					i += static_cast<uint>(lua_tointeger(L, -1) - 1);
					lua_pop(L, 1);
				}
				else {
					Print("[!][EEex.dll] EEex_Sprite_LuaHook_ReadExtraEffectListUnmarshal() failed, the game will most likely crash!\n");
				}
			}
			else { // Not EEex binary data; normal effect

				// Read the sprite's UUID (stored as a LOCALS instance)
				if (!EEex::bNoUUID) {

					ExSpriteData& exData = exSpriteDataMap[pSprite];

					if (pEffectBase->m_effectId == 187) {

						if (strncmp(pEffectBase->m_scriptName.data, "EEEX_UUID", 32) == 0) {
							exData.uuid = (static_cast<uint64_t>(pEffectBase->m_dWFlags) << 32) | pEffectBase->m_effectAmount;
						}
					}
				}

				// Normal effect decode
				CGameEffect *const pEffect = CGameEffect::DecodeEffectFromBase(pEffectBase);
				this->AddTail(pEffect);
			}
		}
	}
}

////////////
// Action //
////////////

void EEex::Action_Hook_OnAfterSpriteStartedAction(CGameSprite* pSprite) {

	STUTTER_LOG_START(void, "EEex::Action_Hook_OnAfterSpriteStartedAction")

	lua_State *const L = luaState();

	auto& enableActionListenerEffects = exStatDataMap[pSprite->GetActiveStats()].enableActionListenerEffects;
	if (!enableActionListenerEffects.empty()) {

		tolua_pushusertype(L, pSprite, "CGameSprite");                               // 1 [ ..., pSpriteUD ]
		tolua_pushusertype(L, &pSprite->m_curAction, "CAIAction");                   // 2 [ ..., pSpriteUD, pActionUD ]
		lua_getglobal(L, "EEex_Action_Private_EnabledSpriteStartedActionListeners"); // 3 [ ..., pSpriteUD, pActionUD, EEex_Action_Private_EnabledSpriteStartedActionListeners ]

		for (auto& data : enableActionListenerEffects) {

			if (CGameEffect *const pEffect = data.pEffect; pEffect->m_effectAmount != 0) {

				lua_pushstring(L, data.funcName);                                    // 4 [ ..., pSpriteUD, pActionUD, EEex_Action_Private_EnabledSpriteStartedActionListeners, funcName ]
				lua_rawget(L, -2);                                                   // 4 [ ..., pSpriteUD, pActionUD, EEex_Action_Private_EnabledSpriteStartedActionListeners, EEex_Action_Private_EnabledSpriteStartedActionListeners[funcName] ]

				if (lua_isfunction(L, -1)) {
					luaCallProtected(L, 3, 0, [&](int base) {
																					 // 4 [ ..., pSpriteUD, pActionUD, EEex_Action_Private_EnabledSpriteStartedActionListeners, EEex_Action_Private_EnabledSpriteStartedActionListeners[funcName], ... ]
						lua_pushvalue(L, base);                                      // 5 [ ..., pSpriteUD, pActionUD, EEex_Action_Private_EnabledSpriteStartedActionListeners, EEex_Action_Private_EnabledSpriteStartedActionListeners[funcName], ..., EEex_Action_Private_EnabledSpriteStartedActionListeners[funcName] ]
						lua_pushvalue(L, base - 3);                                  // 6 [ ..., pSpriteUD, pActionUD, EEex_Action_Private_EnabledSpriteStartedActionListeners, EEex_Action_Private_EnabledSpriteStartedActionListeners[funcName], ..., EEex_Action_Private_EnabledSpriteStartedActionListeners[funcName], pSpriteUD ]
						lua_pushvalue(L, base - 2);                                  // 7 [ ..., pSpriteUD, pActionUD, EEex_Action_Private_EnabledSpriteStartedActionListeners, EEex_Action_Private_EnabledSpriteStartedActionListeners[funcName], ..., EEex_Action_Private_EnabledSpriteStartedActionListeners[funcName], pSpriteUD, pActionUD ]
						tolua_pushusertype(L, pEffect, "CGameEffect");               // 8 [ ..., pSpriteUD, pActionUD, EEex_Action_Private_EnabledSpriteStartedActionListeners, EEex_Action_Private_EnabledSpriteStartedActionListeners[funcName], ..., EEex_Action_Private_EnabledSpriteStartedActionListeners[funcName], pSpriteUD, pActionUD, pEffect ]
					});
				}
				else {
					FPrint("[!][EEex.dll] op409 (EnableActionListener) - Attempted to call invalid function \"%s\"\n", data.funcName);
				}

				lua_pop(L, 1);                                                       // 3 [ ..., pSpriteUD, pActionUD, EEex_Action_Private_EnabledSpriteStartedActionListeners ]
			}
		}

		lua_pop(L, 3);                                                               // 0 [ ... ]
	}

	luaCallProtected(L, 1, 0, [&](int base) {
		lua_getglobal(L, "EEex_Action_LuaHook_OnAfterSpriteStartedAction");          // 1 [ ..., EEex_Action_Hook_OnAfterSpriteStartedAction ]
		tolua_pushusertype(L, pSprite, "CGameSprite");                               // 2 [ ..., EEex_Action_Hook_OnAfterSpriteStartedAction, pSpriteUD ]
	});
																					 // 0 [ ... ]
	STUTTER_LOG_END
}

//////////
// Menu //
//////////

void EEex::Menu_Hook_CheckApplyTextScrollbarPad(uiItem* pItem, SDL_Rect* pItemArea) {

	if (pItem->scrollbar.bam == nullptr) {
		return;
	}

	bool bScrollbarVisible = pItem->area.h < pItem->scrollbar.contentHeight;

	if (pItem->name != nullptr) {
		if (auto itr = exForceScrollbarRenderForItemName.find(pItem->name); itr != exForceScrollbarRenderForItemName.end()) {
			bScrollbarVisible = itr->second;
		}
	}

	ExUIItemData& exData = exUIItemData[pItem];

	if (!bScrollbarVisible && exData.bCollapseScrollbarPadWhenHidden.value_or(EEex::Menu_UniversalScrollbarPadCollapsing)) {
		return;
	}

	pItemArea->w -= 16 + exData.nExtraScrollbarPad;
}

void EEex::Menu_Hook_OnBeforeListRenderingItem(uiItem* item, SDL_Rect* window, SDL_Rect* rClipBase, int alpha, uiMenu* menu, uiItem* list) {

	if (!EEex::Menu_LuaHook_BeforeListRenderingItem_Enabled) {
		return;
	}

	lua_State *const L = sharedState().LuaState();

	luaCallProtected(L, 6, 0, [&](int _) {
		lua_getglobal(L, "EEex_Menu_LuaHook_BeforeListRenderingItem"); // 1 [ ..., EEex_Menu_LuaHook_BeforeListRenderingItem ]
		tolua_pushusertype(L, list, "uiItem");                         // 2 [ ..., EEex_Menu_LuaHook_BeforeListRenderingItem, list ]
		tolua_pushusertype(L, item, "uiItem");                         // 3 [ ..., EEex_Menu_LuaHook_BeforeListRenderingItem, list, item ]
		tolua_pushusertype(L, window, "SDL_Rect");                     // 4 [ ..., EEex_Menu_LuaHook_BeforeListRenderingItem, list, item, window ]
		tolua_pushusertype(L, rClipBase, "SDL_Rect");                  // 5 [ ..., EEex_Menu_LuaHook_BeforeListRenderingItem, list, item, window, rClipBase ]
		lua_pushinteger(L, alpha);                                     // 6 [ ..., EEex_Menu_LuaHook_BeforeListRenderingItem, list, item, window, rClipBase, alpha ]
		tolua_pushusertype(L, menu, "uiMenu");                         // 7 [ ..., EEex_Menu_LuaHook_BeforeListRenderingItem, list, item, window, rClipBase, alpha, menu ]
	});
}

void EEex::Menu_Hook_OnBeforeMenuStackSave() {

	lua_State *const L = luaState();

	luaCallProtected(L, 0, 0, [&](int _) {
		lua_getglobal(L, "EEex_Menu_LuaHook_BeforeMenuStackSave"); // 1 [ ..., EEex_Menu_LuaHook_BeforeMenuStackSave ]
	});

	exUIItemData.clear();
}

void EEex::Menu_Hook_FreeUITemplate(uiItem* pItem) {

	if (p_capture->item == pItem) {
		p_uiKillCapture();
	}

	exUIItemData.erase(pItem);

	if (pItem == exInUseCaptureItem) {
		exInUseCaptureItemDeleted = true;
	}
	else {
		p_free(pItem);
	}
}

bool __cdecl EEex::Override_uiEventMenuStack(SDL_Event* pEvent, SDL_Rect* pWindow) {

	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;

	if (p_uiIsHidden() && pChitin->pActiveEngine == pChitin->m_pEngineWorld) {
		return false;
	}

	bool toReturn = false;

	// Fix: capture item might be deleted by the event stack processing, but the engine's treatment of the capture item's lifetime is messy,
	//      leading to situations where the engine might attempt to access the capture item even after its possible deletion. This patch
	//      keeps the capture item alive until after the event stack processing.
	//
	exInUseCaptureItemDeleted = false;
	exInUseCaptureItem = p_capture->item;

	if (*p_g_overlayMenu != nullptr && p_eventMenu(*p_g_overlayMenu, pEvent, pWindow)) {
		toReturn = true;
	}
	else {
		for (int nIndex = getMenuStackTop(); ; --nIndex) {

			uiMenu *const pMenu = getStackMenu(nIndex);

			if (pMenu == nullptr) {
				toReturn = false;
				break;
			}

			if (p_eventMenu(pMenu, pEvent, pWindow)) {
				toReturn = true;
				break;
			}
		}
	}

	if (exInUseCaptureItemDeleted) {
		p_free(exInUseCaptureItem);
	}
	exInUseCaptureItem = nullptr;

	return toReturn;
}

////////////////
// Projectile //
////////////////

__forceinline static constexpr __int32 operator&(const EEex::ProjectileType a, const EEex::ProjectileType b) {
	return static_cast<__int32>(a) & static_cast<__int32>(b);
}

__forceinline static constexpr EEex::ProjectileType operator|(const EEex::ProjectileType a, const EEex::ProjectileType b) {
	return static_cast<EEex::ProjectileType>(static_cast<__int32>(a) | static_cast<__int32>(b));
}

static EEex::ProjectileType getProjectileType(CProjectile* pProjectile) {

	if (pProjectile != nullptr) {
		const uintptr_t vfptr = *reinterpret_cast<uintptr_t*>(pProjectile);
		if (auto found = projVFTableToType.find(vfptr); found != projVFTableToType.end()) {
			return found->second.second;
		}
	}

	return EEex::ProjectileType::Unknown;
}

static void CProjectileTravelDoor_GetStartingPos(
	lua_State* L, CProjectile* pProjectile, CGameArea* pArea, CGameAIBase* pSourceObject, CGameObject* pTargetObject, int nTargetPosX, int nTargetPosY, int nHeight)
{
	CPoint startPos;

	if (pTargetObject == nullptr) {
		startPos.x = nTargetPosX;
		startPos.y = nTargetPosY;
	}
	else {
		switch(pTargetObject->virtual_GetObjectType()) {
			case CGameObjectType::NONE:
			case CGameObjectType::AIBASE:
			case CGameObjectType::SOUND:
			case CGameObjectType::SPAWNING:
			case CGameObjectType::STATIC:
			case CGameObjectType::SPRITE:
			case CGameObjectType::OBJECT_MARKER:
			case static_cast<CGameObjectType>(0x50):
			case CGameObjectType::TEMPORAL:
			case CGameObjectType::AREA_AI:
			case CGameObjectType::FIREBALL:
			case CGameObjectType::GAME_AI: {
				startPos.x = pTargetObject->m_pos.x;
				startPos.y = pTargetObject->m_pos.y - 1;
				break;
			}
			case CGameObjectType::CONTAINER: {
				CGameContainer *const pContainer = reinterpret_cast<CGameContainer*>(pTargetObject);
				startPos.x = pContainer->m_posTrapOrigin.x;
				startPos.y = pContainer->m_posTrapOrigin.y - 1;
				break;
			}
			case CGameObjectType::DOOR: {
				CGameDoor *const pDoor = reinterpret_cast<CGameDoor*>(pTargetObject);
				startPos.x = pDoor->m_posXTrapOrigin;
				startPos.y = pDoor->m_posYTrapOrigin - 1;
				break;
			}
			case CGameObjectType::TRIGGER: {
				CGameTrigger *const pTrigger = reinterpret_cast<CGameTrigger*>(pTargetObject);
				startPos.x = pTrigger->m_posTrapOrigin.x;
				startPos.y = pTrigger->m_posTrapOrigin.y - 1;
				break;
			}
			default: {
				// Vanilla bug
				--startPos.y;
				break;
			}
		}
	}

	lua_pushinteger(L, startPos.x);
	lua_pushinteger(L, startPos.y);
	lua_pushinteger(L, 0);
}

static void CProjectileBAM_GetStartingPos(
	lua_State* L, CProjectile* pProjectile, CGameArea* pArea, CGameAIBase* pSourceObject, CGameObject* pTargetObject, int nTargetPosX, int nTargetPosY, int nHeight)
{
	CPoint startingPos;
	int nPosZ;

	CPoint targetPos;

	if (pTargetObject == nullptr)
	{
		targetPos.x = nTargetPosX;
		targetPos.y = nTargetPosY;
	}
	else
	{
		targetPos = pTargetObject->m_pos;
	}

	if ((pProjectile->m_extFlags & 0x3000) == 0) // NOT Falling path (12) or Comet (13)
	{
		if (pSourceObject == nullptr)
		{
			return; // Fail
		}

		if ((pProjectile->m_extFlags & 8) == 0) // NOT Hit immediately (3)
		{
			CProjectile::GetStart(pSourceObject->m_id, &startingPos, 1);

			if (pSourceObject->virtual_GetObjectType() == CGameObjectType::SPRITE)
			{
				const int nSearchDeltaX = targetPos.x / 16 - startingPos.x / 16;
				const int nSearchDeltaY = targetPos.y / 12 - startingPos.y / 12;

				if (nSearchDeltaX * nSearchDeltaX + nSearchDeltaY * nSearchDeltaY < 3)
				{
					startingPos.x = pSourceObject->m_pos.x;
					startingPos.y = pSourceObject->m_pos.y;
				}
			}
		}
		else // Hit immediately (3)
		{
			if (pTargetObject == nullptr)
			{
				startingPos = targetPos;
			}
			else
			{
				pProjectile->GetStart(pTargetObject->m_id, &startingPos, 1);
			}
		}

		nPosZ = pProjectile->DetermineHeight(pSourceObject);
	}
	else // Falling path (12) or Comet (13)
	{
		startingPos = targetPos;
		nPosZ = pArea->m_cInfinity.rViewPort.bottom - pArea->m_cInfinity.rViewPort.top;

		if ((pProjectile->m_extFlags & 0x2000) != 0) // Comet (13)
		{
			if ((pProjectile->m_extFlags & 0x1000) == 0) // NOT Falling path (12)
			{
				startingPos.x = targetPos.x + (nPosZ / pProjectile->m_speed) * pProjectile->m_lanceWidth;
			}
			else // Falling path (12)
			{
				startingPos.x = targetPos.x - (nPosZ / pProjectile->m_speed) * pProjectile->m_lanceWidth;
			}
		}
	}

	lua_pushinteger(L, startingPos.x);
	lua_pushinteger(L, startingPos.y);
	lua_pushinteger(L, nPosZ);
}

static void CProjectileSpellHit_GetStartingPos(
	lua_State* L, CProjectile* pProjectile, CGameArea* pArea, CGameAIBase* pSourceObject, CGameObject* pTargetObject, int nTargetPosX, int nTargetPosY, int nHeight)
{
	CPoint startPos;

	if (pTargetObject == nullptr) {
		// Use target pos
		startPos.x = nTargetPosX;
		startPos.y = nTargetPosY;
	}
	else {
		switch (pTargetObject->virtual_GetObjectType()) {
			case CGameObjectType::NONE:
			case CGameObjectType::AIBASE:
			case CGameObjectType::SOUND:
			case CGameObjectType::SPAWNING:
			case CGameObjectType::STATIC:
			case CGameObjectType::SPRITE:
			case CGameObjectType::OBJECT_MARKER:
			case static_cast<CGameObjectType>(0x50):
			case CGameObjectType::TEMPORAL:
			case CGameObjectType::AREA_AI:
			case CGameObjectType::FIREBALL:
			case CGameObjectType::GAME_AI: {
				startPos = pTargetObject->m_pos;
				break;
			}
			case CGameObjectType::CONTAINER: {
				CGameContainer *const pContainer = reinterpret_cast<CGameContainer*>(pTargetObject);
				startPos = pContainer->m_posTrapOrigin;
				break;
			}
			case CGameObjectType::DOOR: {
				CGameDoor *const pDoor = reinterpret_cast<CGameDoor*>(pTargetObject);
				startPos.x = pDoor->m_posXTrapOrigin;
				startPos.y = pDoor->m_posYTrapOrigin;
				break;
			}
			case CGameObjectType::TRIGGER: {
				CGameTrigger *const pTrigger = reinterpret_cast<CGameTrigger*>(pTargetObject);
				startPos = pTrigger->m_posTrapOrigin;
				break;
			}
			default: {
				// Vanilla bug
				break;
			}
		}
	}

	lua_pushinteger(L, startPos.x);
	lua_pushinteger(L, startPos.y + 1);
	lua_pushinteger(L, nHeight);
}

void EEex::GetProjectileStartingPos(
	lua_State* L, CProjectile* pProjectile, CGameArea* pArea, CGameAIBase* pSourceObject, CGameObject* pTargetObject, int nTargetPosX, int nTargetPosY, int nHeight)
{
	if (pProjectile == nullptr || pArea == nullptr) {
		return; // Fail
	}

	switch (getProjectileType(pProjectile)) {

		///////////////////////
		// CProjectile based //
		///////////////////////

		case (EEex::ProjectileType::CProjectile): {
			break;
		}
		case (EEex::ProjectileType::CProjectileInstant): {
			break;
		}
		case (EEex::ProjectileType::CProjectileSkyStrike): {

			if (pTargetObject == nullptr) {
				lua_pushinteger(L, nTargetPosX);
				lua_pushinteger(L, nTargetPosY);
				lua_pushinteger(L, 0);
			}
			else {
				lua_pushinteger(L, pTargetObject->m_pos.x);
				lua_pushinteger(L, pTargetObject->m_pos.y + 13);
				lua_pushinteger(L, 0);
			}

			break;
		}
		case (EEex::ProjectileType::CProjectileTravelDoor): {
			CProjectileTravelDoor_GetStartingPos(L, pProjectile, pArea, pSourceObject, pTargetObject, nTargetPosX, nTargetPosY, nHeight);
			break;
		}

		//////////////////////////
		// CProjectileBAM based //
		//////////////////////////

		case (EEex::ProjectileType::CProjectileArea):
		case (EEex::ProjectileType::CProjectileBAM):
		case (EEex::ProjectileType::CProjectileColorSpray):
		case (EEex::ProjectileType::CProjectileFireHands):
		case (EEex::ProjectileType::CProjectileMushroom):       // op141 uses alternate Fire() method
		case (EEex::ProjectileType::CProjectileNewScorcher):
		case (EEex::ProjectileType::CProjectileScorcher):
		case (EEex::ProjectileType::CProjectileSegment):        // CProjectileConeOfCold::DoLayers() uses alternate Fire() method
		case (EEex::ProjectileType::CProjectileSkyStrikeBAM): {
			CProjectileBAM_GetStartingPos(L, pProjectile, pArea, pSourceObject, pTargetObject, nTargetPosX, nTargetPosY, nHeight);
			break;
		}
		case (EEex::ProjectileType::CProjectileChain): {
			lua_pushinteger(L, nTargetPosX);
			lua_pushinteger(L, nTargetPosY);
			lua_pushinteger(L, nHeight);
			break;
		}
		case (EEex::ProjectileType::CProjectileConeOfCold): {

			if (pSourceObject == nullptr) {
				break; // Fail
			}

			CPoint startPos;
			CProjectile::GetStart(pSourceObject->m_id, &startPos, 1);

			if (const int nDeltaX = nTargetPosX - startPos.x; nDeltaX < -10) {
				startPos.x -= 10;
			}
			else if (nDeltaX > 10) {
				startPos.x += 10;
			}

			if (const int nDeltaY = nTargetPosY - startPos.y; nDeltaY < -10) {
				startPos.y -= 10;
			}
			else if (nDeltaY > 10) {
				startPos.y += 10;
			}

			lua_pushinteger(L, nTargetPosX);
			lua_pushinteger(L, nTargetPosY);
			lua_pushinteger(L, nHeight);
			break;
		}
		case (EEex::ProjectileType::CProjectileFall): {

			CProjectileFall *const pProjectileFall = reinterpret_cast<CProjectileFall*>(pProjectile);
			CPoint targetPos;

			if (pTargetObject == nullptr) {
				targetPos.x = nTargetPosX;
				targetPos.y = nTargetPosY;
			}
			else {
				targetPos.x = pTargetObject->m_pos.x;
				targetPos.y = pTargetObject->m_pos.y;
			}

			CPoint startPos;
			const int nPosZ = pArea->m_cInfinity.rViewPort.bottom - pArea->m_cInfinity.rViewPort.top;

			if (pProjectileFall->m_sideMove) {
				startPos.x = targetPos.x - (nPosZ / pProjectileFall->m_speed) * pProjectileFall->m_nSideSpeed;
				startPos.y = targetPos.y;
			}
			else {
				startPos = targetPos;
			}

			lua_pushinteger(L, startPos.x);
			lua_pushinteger(L, startPos.y);
			lua_pushinteger(L, nPosZ);
			break;
		}
		case (EEex::ProjectileType::CProjectileMulti): {

			if (pProjectile->m_canBeSeen) { // Actually means no decoder was provided
				CProjectileBAM_GetStartingPos(L, pProjectile, pArea, pSourceObject, pTargetObject, nTargetPosX, nTargetPosY, nHeight);
				break;
			}

			if (pSourceObject == nullptr || pTargetObject == nullptr) {
				break; // Fail
			}

			// Not actually added to area
			lua_pushinteger(L, pSourceObject->m_pos.x);
			lua_pushinteger(L, pSourceObject->m_pos.y);
			lua_pushinteger(L, 0);
			break;
		}

		///////////////////////////////
		// CProjectileSpellHit based //
		///////////////////////////////

		case (EEex::ProjectileType::CProjectileAmbiant): {
			lua_pushinteger(L, nTargetPosX);
			lua_pushinteger(L, nTargetPosY);
			lua_pushinteger(L, nHeight);
			break;
		}
		case (EEex::ProjectileType::CProjectileSpellHit): {
			CProjectileSpellHit_GetStartingPos(L, pProjectile, pArea, pSourceObject, pTargetObject, nTargetPosX, nTargetPosY, nHeight);
			break;
		}
	}
}

LuaTypeContainer callMutatorFunction(
	lua_State* L,
	const char* mutatorTableName,
	const char* mutatorFunctionName,
	int argumentsTableIndex)
{
	argumentsTableIndex = lua_absindex(L, argumentsTableIndex);
	lua_getglobal(L, mutatorTableName);                // 1 [ ..., mutatorTable ]

	if (lua_type(L, -1) == LUA_TTABLE) {

		lua_pushstring(L, mutatorFunctionName);        // 2 [ ..., mutatorTable, mutatorFunctionName ]
		lua_rawget(L, -2);                             // 2 [ ..., mutatorTable, mutatorFunction ]
		int mutatorFuncType = lua_type(L, -1);

		if (mutatorFuncType == LUA_TFUNCTION) {

			if (luaCallProtected(L, 1, 1, [&](int top) {
													   // 2 [ ..., mutatorTable, mutatorFunction, ... ]
				lua_pushvalue(L, top);                 // 3 [ ..., mutatorTable, mutatorFunction, ..., mutatorFunction ]
				lua_pushvalue(L, argumentsTableIndex); // 4 [ ..., mutatorTable, mutatorFunction, ..., mutatorFunction, argumentsTable ]
			})) {
													   // 3 [ ..., mutatorTable, mutatorFunction, retVal ]
				const LuaTypeContainer toRet = getLuaTypeContainer(L, -1);
				lua_pop(L, 3);                         // 0 [ ... ]
				return toRet;
			}
													   // 2 [ ..., mutatorTable, mutatorFunction ]
		}
		else if (mutatorFuncType != LUA_TNIL) {
			FPrint("[!][EEex.dll] op408 (ProjectileMutator) - Attempted to use an invalid \"%s\" value under: \"%s\"\n", mutatorFunctionName, mutatorTableName);
		}
		lua_pop(L, 2);                                 // 0 [ ... ]
	}
	else {
		FPrint("[!][EEex.dll] op408 (ProjectileMutator) - Attempted to use an invalid mutator table: \"%s\"\n", mutatorTableName);
		lua_pop(L, 1);                                 // 0 [ ... ]
	}

	return LuaTypeContainer{};
}

LuaTypeContainer processMutatorFunctions(
	lua_State* L,
	const std::optional<std::vector<CGameEffect*>*>& projectileMutatorEffects,
	std::function<LuaTypeContainer(const char*, std::optional<int>)> func)
{
	if (EEex::Projectile_LuaHook_GlobalMutators_Enabled) {

		lua_getglobal(L, "EEex_Projectile_Private_GlobalMutators");   // 1 [ ..., EEex_Projectile_Private_GlobalMutators ]
		lua_pushnil(L);                                               // 2 [ ..., EEex_Projectile_Private_GlobalMutators, nil ]
		while (lua_next(L, -2)) {
																	  // 3 [ ..., EEex_Projectile_Private_GlobalMutators, k, v -> mutatorTableName ]
			LuaTypeContainer retType = func(lua_tostring(L, -1), {});
			if (retType.valid && retType.type != LUA_TNIL) {
				lua_pop(L, 3);                                        // 0 [ ... ]
				return retType;
			}

			lua_pop(L, 1);                                            // 2 [ ..., EEex_Projectile_Private_GlobalMutators, k ]
		}
																	  // 1 [ ..., EEex_Projectile_Private_GlobalMutators ]
		lua_pop(L, 1);                                                // 0 [ ... ]
	}

	if (projectileMutatorEffects.has_value()) {

		for (CGameEffect *const pEffect : **projectileMutatorEffects) {

			tolua_pushusertype(L, pEffect, "CGameEffect");         // 1 [ ..., pEffectUD ]

			char mutatorTableName[9];
			pEffect->m_res.toNullTerminatedStr(mutatorTableName);

			LuaTypeContainer retType = func(mutatorTableName, -1);
			if (retType.valid && retType.type != LUA_TNIL) {
				lua_pop(L, 2);                                     // 0 [ ... ]
				return retType;
			}

			lua_pop(L, 1);                                         // 0 [ ... ]
		}
	}

	return LuaTypeContainer{};
}

std::optional<std::vector<CGameEffect*>*> getProjectileMutatorEffects(CGameAIBase *const pDecoder) {

	if (isSprite(pDecoder, true)) {
		CGameSprite *const pSprite = reinterpret_cast<CGameSprite*>(pDecoder);
		auto projectileMutatorEffects = &exStatDataMap[pSprite->GetActiveStats()].projectileMutatorEffects;
		return { projectileMutatorEffects };
	}

	return {};
}

#ifdef PROJECTILE_MUTATORS_DISABLED
	#define GUARD_GET_PROJECTILE_MUTATOR_EFFECTS(shortCircuitRetVal)        \
		return shortCircuitRetVal;                                          \
		std::optional<std::vector<CGameEffect*>*> projectileMutatorEffects;
#else
	#define GUARD_GET_PROJECTILE_MUTATOR_EFFECTS(shortCircuitRetVal)                                \
		auto projectileMutatorEffects = getProjectileMutatorEffects(pDecoder);                      \
		if (!EEex::Projectile_LuaHook_GlobalMutators_Enabled                                        \
			&& (!projectileMutatorEffects.has_value() || projectileMutatorEffects.value()->empty()) \
		)                                                                                           \
		{                                                                                           \
			return shortCircuitRetVal;                                                              \
		}
#endif

#define NORET

int EEex::Projectile_Hook_ShouldIncludeDeadSprites(const CProjectileArea* pProjectile) {
	return (pProjectile->m_fireBallFlags & 0x10000) != 0;
}

ushort EEex::Projectile_Hook_OnBeforeDecode(ushort nProjectileType, CGameAIBase* pDecoder, uintptr_t pRetPtr) {

	STUTTER_LOG_START(ushort, "EEex::Projectile_Hook_OnBeforeDecode")

	GUARD_GET_PROJECTILE_MUTATOR_EFFECTS(-1)

	lua_State *const L = luaState();
	const int myBase = lua_gettop(L);

	pushGlobalIndexedByInt(L, "EEex_Projectile_Private_DecodeSources", pRetPtr);                // 1 [ ..., decodeSource ]
	pushGameObjectUD(L, pDecoder);                                                              // 2 [ ..., decodeSource, pDecoderUD ]
	lua_pushinteger(L, nProjectileType);                                                        // 3 [ ..., decodeSource, pDecoderUD, nProjectileType ]

	LuaTypeContainer newType = processMutatorFunctions(L, projectileMutatorEffects,
		[&](const char* mutatorTableName, std::optional<int> originatingEffectIndex) -> LuaTypeContainer
	{
																								// 3 [ ..., decodeSource, pDecoderUD, nProjectileType, ... ]
		if (originatingEffectIndex.has_value()) {
			originatingEffectIndex = lua_absindex(L, *originatingEffectIndex);
		}

		lua_newtable(L);                                                                        // 4 [ ..., decodeSource, pDecoderUD, nProjectileType, ..., argsT ]

		setImmediateTableValue(L, "decodeSource",      myBase + 1);
		setImmediateTableValue(L, "originatingSprite", myBase + 2);
		setImmediateTableValue(L, "projectileType",    myBase + 3);

		if (originatingEffectIndex.has_value()) {
			setImmediateTableValue(L, "originatingEffect", *originatingEffectIndex);
		}

		LuaTypeContainer newType = callMutatorFunction(L, mutatorTableName, "typeMutator", -1); // 4 [ ..., decodeSource, pDecoderUD, nProjectileType, ..., argsT ]
		lua_pop(L, 1);                                                                          // 3 [ ..., decodeSource, pDecoderUD, nProjectileType, ... ]

		if (newType.valid && newType.type != LUA_TNIL) {
			if (newType.type == LUA_TNUMBER) {
				return newType;
			}
			else {
				FPrint("[!][EEex.dll] op408 (ProjectileMutator) - Attempted to use an invalid return value from typeMutator under: \"%s\"\n", mutatorTableName);
			}
		}

		return LuaTypeContainer{};
	});
																								// 3 [ ..., decodeSource, pDecoderUD, nProjectileType ]
	lua_pop(L, 3);                                                                              // 0 [ ... ]
	return newType.valid ? static_cast<ushort>(newType.value.integer) : -1;

	STUTTER_LOG_END
}

void EEex::Projectile_Hook_OnAfterDecode(CProjectile* pProjectile, CGameAIBase* pDecoder, uintptr_t pRetPtr) {

	STUTTER_LOG_START(void, "EEex::Projectile_Hook_OnAfterDecode")

	GUARD_GET_PROJECTILE_MUTATOR_EFFECTS(NORET)

	lua_State *const L = luaState();
	const int myBase = lua_gettop(L);

	pushGlobalIndexedByInt(L, "EEex_Projectile_Private_DecodeSources", pRetPtr);                                    // 1 [ ..., decodeSource ]
	pushProjectileUD(L, pProjectile);                                                                               // 2 [ ..., decodeSource, pProjectileUD ]
	pushGameObjectUD(L, pDecoder);                                                                                  // 3 [ ..., decodeSource, pProjectileUD, pDecoderUD ]

	processMutatorFunctions(L, projectileMutatorEffects,
		[&](const char* mutatorTableName, std::optional<int> originatingEffectIndex) -> LuaTypeContainer
	{
																													// 3 [ ..., decodeSource, pProjectileUD, pDecoderUD, ... ]
		if (originatingEffectIndex.has_value()) {
			originatingEffectIndex = lua_absindex(L, *originatingEffectIndex);
		}

		lua_newtable(L);                                                                                            // 4 [ ..., decodeSource, pProjectileUD, pDecoderUD, ..., argsT ]

		setImmediateTableValue(L, "decodeSource",      myBase + 1);
		setImmediateTableValue(L, "projectile",        myBase + 2);
		setImmediateTableValue(L, "originatingSprite", myBase + 3);

		if (originatingEffectIndex.has_value()) {
			setImmediateTableValue(L, "originatingEffect", *originatingEffectIndex);
		}

		LuaTypeContainer blockFurtherMutations = callMutatorFunction(L, mutatorTableName, "projectileMutator", -1); // 4 [ ..., decodeSource, pProjectileUD, pDecoderUD, ..., argsT ]
		lua_pop(L, 1);                                                                                              // 3 [ ..., decodeSource, pProjectileUD, pDecoderUD, ... ]

		if (blockFurtherMutations.valid && blockFurtherMutations.type != LUA_TNIL) {
			if (blockFurtherMutations.type == LUA_TBOOLEAN) {
				if (blockFurtherMutations.value.boolean) {
					return blockFurtherMutations;
				}
			}
			else {
				FPrint("[!][EEex.dll] op408 (ProjectileMutator) - Attempted to use an invalid return value from projectileMutator under: \"%s\"\n", mutatorTableName);
			}
		}

		return LuaTypeContainer{};
	});
																													// 3 [ ..., decodeSource, pProjectileUD, pDecoderUD ]
	lua_pop(L, 3);                                                                                                  // 0 [ ... ]

	STUTTER_LOG_END
}

void EEex::Projectile_Hook_OnBeforeAddEffect(CProjectile* pProjectile, CGameAIBase* pDecoder, CGameEffect* pEffect, uintptr_t pRetPtr) {

	STUTTER_LOG_START(void, "EEex::Projectile_Hook_OnBeforeAddEffect")

	GUARD_GET_PROJECTILE_MUTATOR_EFFECTS(NORET)

	lua_State *const L = luaState();
	const int myBase = lua_gettop(L);

	pushGlobalIndexedByInt(L, "EEex_Projectile_Private_AddEffectSources", pRetPtr);                             // 1 [ ..., addEffectSource ]
	pushProjectileUD(L, pProjectile);                                                                           // 2 [ ..., addEffectSource, pProjectileUD ]
	pushGameObjectUD(L, pDecoder);                                                                              // 3 [ ..., addEffectSource, pProjectileUD, pDecoderUD ]
	tolua_pushusertype(L, pEffect, "CGameEffect");                                                              // 4 [ ..., addEffectSource, pProjectileUD, pDecoderUD, pEffectUD ]

	processMutatorFunctions(L, projectileMutatorEffects,
		[&](const char* mutatorTableName, std::optional<int> originatingEffectIndex) -> LuaTypeContainer
	{
																												// 4 [ ..., addEffectSource, pProjectileUD, pDecoderUD, pEffectUD, ... ]
		if (originatingEffectIndex.has_value()) {
			originatingEffectIndex = lua_absindex(L, *originatingEffectIndex);
		}

		lua_newtable(L);                                                                                        // 5 [ ..., addEffectSource, pProjectileUD, pDecoderUD, pEffectUD, ..., argsT ]

		setImmediateTableValue(L, "addEffectSource",   myBase + 1);
		setImmediateTableValue(L, "projectile",        myBase + 2);
		setImmediateTableValue(L, "originatingSprite", myBase + 3);
		setImmediateTableValue(L, "effect",            myBase + 4);

		if (originatingEffectIndex.has_value()) {
			setImmediateTableValue(L, "originatingEffect", *originatingEffectIndex);
		}

		LuaTypeContainer blockFurtherMutations = callMutatorFunction(L, mutatorTableName, "effectMutator", -1); // 5 [ ..., addEffectSource, pProjectileUD, pDecoderUD, pEffectUD, ..., argsT ]
		lua_pop(L, 1);                                                                                          // 4 [ ..., addEffectSource, pProjectileUD, pDecoderUD, pEffectUD, ... ]

		if (blockFurtherMutations.valid && blockFurtherMutations.type != LUA_TNIL) {
			if (blockFurtherMutations.type == LUA_TBOOLEAN) {
				if (blockFurtherMutations.value.boolean) {
					return blockFurtherMutations;
				}
			}
			else {
				FPrint("[!][EEex.dll] op408 (ProjectileMutator) - Attempted to use an invalid return value from effectMutator under: \"%s\"\n", mutatorTableName);
			}
		}

		return LuaTypeContainer{};
	});
																												// 4 [ ..., addEffectSource, pProjectileUD, pDecoderUD, pEffectUD ]
	lua_pop(L, 4);                                                                                              // 0 [ ... ]

	STUTTER_LOG_END
}

#undef GUARD_GET_PROJECTILE_MUTATOR_EFFECTS
#undef NORET

////////////
// Script //
////////////

void EEex::Script_Hook_OnRead(CAIScript* pScript, bool bPlayerScript) {

	STUTTER_LOG_START(void, "EEex::Script_Hook_OnRead")

	exScriptDataMap[pScript].bPlayerScript = bPlayerScript;

	STUTTER_LOG_END
}

void EEex::Script_Hook_OnCopy(CAIScript* pSrcScript, CAIScript* pDstScript) {

	STUTTER_LOG_START(void, "EEex::Script_Hook_OnCopy")

	exScriptDataMap[pDstScript].bPlayerScript = exScriptDataMap[pSrcScript].bPlayerScript;

	STUTTER_LOG_END
}

void EEex::Script_Hook_OnDestruct(CAIScript* pScript) {

	STUTTER_LOG_START(void, "EEex::Script_Hook_OnDestruct")

	exScriptDataMap.erase(pScript);

	STUTTER_LOG_END
}

/////////
// Fix //
/////////

// The vanilla version of this function returns incorrect values for start / end in certain situations.
// Written from scratch instead of trying to find the bug with the original implementation.
bool __cdecl EEex::Override_bsearchrange(void* key, void* base, unsigned long long NumOfElements, unsigned long long SizeOfElements,
	int (__fastcall* Compare)(const void*, const void*), int* start, int* end)
{
	int nLeftIndex  = 0;
	int nRightIndex = static_cast<int>(NumOfElements) - 1;

	while (nLeftIndex <= nRightIndex)
	{
		const int nMiddleIndex   = (nLeftIndex + nRightIndex) / 2;
		const int nCompareResult = Compare(reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(base) + nMiddleIndex * SizeOfElements), key);

		if (nCompareResult < 0)
		{
			// key > val[nMiddleIndex], check further to the right
			nLeftIndex = nMiddleIndex + 1;
		}
		else if (nCompareResult == 0)
		{
			// key == val[nMiddleIndex]

			//////////////////////
			// Left Side Search //
			//////////////////////

			int nLeftSideLeftIndex  = nLeftIndex;
			int nLeftSideRightIndex = nMiddleIndex - 1;

			while (nLeftSideLeftIndex <= nLeftSideRightIndex)
			{
				const int nLeftSideMiddleIndex   = (nLeftSideLeftIndex + nLeftSideRightIndex) / 2;
				const int nLeftSideCompareResult = Compare(reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(base) + nLeftSideMiddleIndex * SizeOfElements), key);

				if (nLeftSideCompareResult < 0)
				{
					// Left side compare determined key > val[nLeftSideMiddleIndex], check further to the right
					nLeftSideLeftIndex = nLeftSideMiddleIndex + 1;
				}
				else if (nLeftSideCompareResult == 0)
				{
					// Left side compare determined key == val[nLeftSideMiddleIndex], check further to the left
					nLeftSideRightIndex = nLeftSideMiddleIndex - 1;
				}
				else
				{
					// Left side compare determined key < val[nLeftSideMiddleIndex], check further to the left (should never happen)
					nLeftSideRightIndex = nLeftSideMiddleIndex - 1;
				}
			}

			*start = nLeftSideRightIndex + 1;

			///////////////////////
			// Right Side Search //
			///////////////////////

			int nRightSideLeftIndex  = nMiddleIndex + 1;
			int nRightSideRightIndex = nRightIndex;

			while (nRightSideLeftIndex <= nRightSideRightIndex)
			{
				const int nRightSideMiddleIndex   = (nRightSideLeftIndex + nRightSideRightIndex) / 2;
				const int nRightSideCompareResult = Compare(reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(base) + nRightSideMiddleIndex * SizeOfElements), key);

				if (nRightSideCompareResult < 0)
				{
					// Right side compare determined key > val[nRightSideMiddleIndex], check further to the right (should never happen)
					nRightSideLeftIndex = nRightSideMiddleIndex + 1;
				}
				else if (nRightSideCompareResult == 0)
				{
					// Right side compare determined key == val[nRightSideMiddleIndex], check further to the right
					nRightSideLeftIndex = nRightSideMiddleIndex + 1;
				}
				else
				{
					// Right side compare determined key < val[nRightSideMiddleIndex], check further to the left
					nRightSideRightIndex = nRightSideMiddleIndex - 1;
				}
			}

			*end = nRightSideLeftIndex - 1;
			return true;
		}
		else
		{
			// key < val[nMiddleIndex], check further to the left
			nRightIndex = nMiddleIndex - 1;
		}
	}

	return false;
}

void CGameText::Override_Render(CGameArea* pArea, CVidMode* pVidMode)
{
	if (pVidMode != nullptr)
	{
		pArea->m_lGameTextObjects.AddTail(this->m_id);
		return;
	}

	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;

	if (pChitin->pActiveEngine == pChitin->m_pEngineMap)
	{
		return;
	}

	CInfinity *const pInfinity = &this->m_pArea->m_cInfinity;
	CRect *const pViewPort = &pInfinity->rViewPort;
	const float fZoom = pInfinity->m_fZoom;

	const int nViewPortWidth  = pViewPort->right  - pViewPort->left;
	const int nViewPortHeight = pViewPort->bottom - pViewPort->top;

	const int nStringWidth = this->m_textFont.GetStringLength(&this->m_sText, this->m_nWidth) + 1;

	const int nTextScreenWidth  = (std::min)(nStringWidth, nViewPortWidth);
	const int nTextScreenHeight = this->m_textFont.GetStringHeight(&this->m_sText, nTextScreenWidth);

	// Vanilla Bugfix: Keep text plates centered by accounting for zoom level when calculating world bounds
	// |
	// | const int nTextWorldWidth  = nTextScreenWidth;
	// | const int nTextWorldHeight = nTextScreenHeight;
	// |
	const int nTextWorldWidth  = static_cast<int>(nTextScreenWidth  * fZoom);
	const int nTextWorldHeight = static_cast<int>(nTextScreenHeight * fZoom);

	const int nTextWorldLeft = this->m_pos.x - nTextWorldWidth / 2;
	// |
	// Vanilla Bugfix: Keep text plates above characters instead of centering on the y coordinate
	// |
	// | const int nTextWorldTop    = this->m_pos.y - nTextWorldHeight / 2 - this->m_posZ;
	// |
	const int nTextWorldTop    = this->m_pos.y - nTextWorldHeight - this->m_posZ;
	// |
	const int nTextWorldRight  = nTextWorldLeft + nTextWorldWidth;
	const int nTextWorldBottom = nTextWorldTop  + nTextWorldHeight;

	const int nVisWorldLeft   = pInfinity->nCurrentX;
	const int nVisWorldTop    = pInfinity->nCurrentY;
	const int nVisWorldRight  = nVisWorldLeft + nViewPortWidth;
	const int nVisWorldBottom = nVisWorldTop  + nViewPortHeight;

	if
	(
		nTextWorldLeft < nVisWorldRight
		&&
		nTextWorldTop < nVisWorldBottom
		&&
		nTextWorldRight >= nVisWorldLeft
		&&
		nTextWorldBottom >= nVisWorldTop
		&&
		this->m_pos.x >= nVisWorldLeft && this->m_pos.x < nVisWorldRight
		&&
		this->m_pos.y >= nVisWorldTop && this->m_pos.y < nVisWorldBottom
	)
	{
		const int nScreenLeft = static_cast<int>((pViewPort->left + nTextWorldLeft - nVisWorldLeft) / fZoom);
		const int nScreenTop  = static_cast<int>((pViewPort->top  + nTextWorldTop  - nVisWorldTop)  / fZoom);

		CRect rClip { nScreenLeft, nScreenTop, nScreenLeft + nTextScreenWidth, nScreenTop + nTextScreenHeight };

		if (rClip.left < 0)
		{
			rClip.left = 0;
			rClip.right = nTextScreenWidth;
		}

		this->m_textFont.RenderTextWrap(
			this->m_sText.m_pchData,                             // text
			//
			// Vanilla Bugfix: Render off the left side of the screen correctly
			// |
			// | rClip.left,
			// | rClip.top,
			// |
			nScreenLeft,                                         // x
			nScreenTop,                                          // y
			//
			nTextScreenWidth,                                    // w
			nTextScreenHeight,                                   // h
			&rClip,                                              // rClip
			2,                                                   // halign
			2,                                                   // valign
			*CChitin::p_ENGINE_MODE == CChitin::EngineMode::IWD, // shadow
			true                                                 // backgroundRect
		);
	}
}

void EEex::Fix_Hook_ImplementWSPECIALSpeedColumn(CGameSprite* pSprite, int nProficiencyLevel, bool bOffHand) {

	if (bOffHand) {
		return;
	}

	const C2DArray& WSPECIAL = (*p_g_pBaldurChitin)->m_pObjectGame->m_ruleTables.m_tWeaponSpecialization;
	const CString *const sCell = WSPECIAL.GetAt(2, nProficiencyLevel);

	int nBonus = 0;

	if (sscanf(sCell->m_pchData, "%d", &nBonus) != 1) {
		#pragma warning(disable:6031)
		sscanf(WSPECIAL.m_default.m_pchData, "%d", &nBonus);
		#pragma warning(default:6031)
	}

	pSprite->m_derivedStats.m_nPhysicalSpeed -= nBonus;
}

void EEex::Fix_Hook_OnBeforeUIKillCapture() {

	if (p_capture->item == nullptr || p_capture->item->type != uiItemType::ITEM_EDIT) {
		return;
	}

	p_stopEditCapture();
}

bool EEex::Fix_Hook_OnUIItemCheckRenderScrollbar(uiItem* pItem, bool bVisible) {

	ExUIItemData& exData = exUIItemData[pItem];

	if (exData.bScrollbarVisible != bVisible) {
		exData.bScrollbarVisible = bVisible;
		exNeedRenderRepass = true;
	}

	if (pItem->name != nullptr) {
		if (auto itr = exForceScrollbarRenderForItemName.find(pItem->name); itr != exForceScrollbarRenderForItemName.end()) {
			return itr->second;
		}
	}

	return bVisible;
}

bool EEex::Fix_Hook_ShouldProcessEffectListSkipRolls() {
	return !(*p_g_pBaldurChitin)->m_pObjectGame->m_worldTime.m_active;
}

bool EEex::Fix_Hook_ShouldTransformSpellImmunityStrref(CGameEffect* pEffect, CImmunitySpell* pImmunitySpell) {

	STUTTER_LOG_START(bool, "EEex::Fix_Hook_ShouldTransformSpellImmunityStrref")

	const auto nErrorStrref = pImmunitySpell->m_error;
	return pEffect->m_sourceRes.m_resRef[0] == '\0' && (nErrorStrref == 0xF00074 || nErrorStrref == 0xF00080);

	STUTTER_LOG_END
}

bool EEex::Fix_Hook_SpellImmunityShouldSkipItemIndexing(CGameObject* pGameObject) {

	STUTTER_LOG_START(bool, "EEex::Fix_Hook_SpellImmunityShouldSkipItemIndexing")

	return pGameObject->m_objectType != CGameObjectType::SPRITE;

	STUTTER_LOG_END
}

/////////////
// Trigger //
/////////////

void EEex::Trigger_Hook_OnScriptLevelHit(CGameAIBase* pCaller, unsigned char nScriptLevel) {

	STUTTER_LOG_START(void, "EEex::Trigger_Hook_OnScriptLevelHit")

	for (auto callback : scriptLevelHitCallbacks) {
		callback(pCaller, nScriptLevel);
	}

	STUTTER_LOG_END
}

void EEex::Trigger_Hook_OnConditionResponseHit(int16_t nResponseSetNum) {

	STUTTER_LOG_START(void, "EEex::Trigger_Hook_OnConditionResponseHit")

	for (auto callback : conditionResponseHitCallbacks) {
		callback(nResponseSetNum);
	}

	STUTTER_LOG_END
}

//---------------------------//
//          Exports          //
//---------------------------//

void EEex::RegisterScriptLevelHitCallback(std::function<void(CGameAIBase*, unsigned char)> callback) {
	scriptLevelHitCallbacks.emplace_back(callback);
}

void EEex::RegisterConditionResponseHitCallback(std::function<void(int16_t)> callback) {
	conditionResponseHitCallbacks.emplace_back(callback);
}

void EEex::RegisterTriggerHitCallback(std::function<void(int32_t)> callback) {
	triggerHitCallbacks.emplace_back(callback);
}

void EEex::RegisterTriggerEvaluatedCallback(std::function<void(bool)> callback) {
	triggerEvaluatedCallbacks.emplace_back(callback);
}

//------------------------//
//          Init          //
//------------------------//

void initProjectileMutator() {
	registerProjVFTableType(TEXT("CProjectile::VFTable"),              { "CProjectile",                    EEex::ProjectileType::CProjectile                    });
	registerProjVFTableType(TEXT("CProjectileAmbiant::VFTable"),       { "CProjectileAmbiant",             EEex::ProjectileType::CProjectileAmbiant             });
	registerProjVFTableType(TEXT("CProjectileArea::VFTable"),          { "CProjectileArea",                EEex::ProjectileType::CProjectileArea                });
	registerProjVFTableType(TEXT("CProjectileBAM::VFTable"),           { "CProjectileBAM",                 EEex::ProjectileType::CProjectileBAM                 });
	//registerProjVFTableType(TEXT("CProjectileCallLightning::VFTable"), { "CProjectileCallLightning",       EEex::ProjectileType::CProjectileCallLightning       });
	//registerProjVFTableType(TEXT("CProjectileCastingGlow::VFTable"),   { "CProjectileCastingGlow",         EEex::ProjectileType::CProjectileCastingGlow         });
	registerProjVFTableType(TEXT("CProjectileChain::VFTable"),         { "CProjectileChain",               EEex::ProjectileType::CProjectileChain               });
	registerProjVFTableType(TEXT("CProjectileColorSpray::VFTable"),    { "CProjectileColorSpray",          EEex::ProjectileType::CProjectileColorSpray          });
	registerProjVFTableType(TEXT("CProjectileConeOfCold::VFTable"),    { "CProjectileConeOfCold",          EEex::ProjectileType::CProjectileConeOfCold          });
	registerProjVFTableType(TEXT("CProjectileFall::VFTable"),          { "CProjectileFall",                EEex::ProjectileType::CProjectileFall                });
	registerProjVFTableType(TEXT("CProjectileFireHands::VFTable"),     { "CProjectileFireHands",           EEex::ProjectileType::CProjectileFireHands           });
	registerProjVFTableType(TEXT("CProjectileInstant::VFTable"),       { "CProjectileInstant",             EEex::ProjectileType::CProjectileInstant             });
	//registerProjVFTableType(TEXT("CProjectileInvisibleTravelling"),    { "CProjectileInvisibleTravelling", EEex::ProjectileType::CProjectileInvisibleTravelling });
	//registerProjVFTableType(TEXT("CProjectileLightningBolt"),          { "CProjectileLightningBolt",       EEex::ProjectileType::CProjectileLightningBolt       });
	//registerProjVFTableType(TEXT("CProjectileLightningBoltGround"),    { "CProjectileLightningBoltGround", EEex::ProjectileType::CProjectileLightningBoltGround });
	//registerProjVFTableType(TEXT("CProjectileLightningBounce"),        { "CProjectileLightningBounce",     EEex::ProjectileType::CProjectileLightningBounce     });
	//registerProjVFTableType(TEXT("CProjectileLightningStorm"),         { "CProjectileLightningStorm",      EEex::ProjectileType::CProjectileLightningStorm      });
	//registerProjVFTableType(TEXT("CProjectileMagicMissileMulti"),      { "CProjectileMagicMissileMulti",   EEex::ProjectileType::CProjectileMagicMissileMulti   });
	registerProjVFTableType(TEXT("CProjectileMulti::VFTable"),         { "CProjectileMulti",               EEex::ProjectileType::CProjectileMulti               });
	registerProjVFTableType(TEXT("CProjectileMushroom::VFTable"),      { "CProjectileMushroom",            EEex::ProjectileType::CProjectileMushroom            });
	registerProjVFTableType(TEXT("CProjectileNewScorcher::VFTable"),   { "CProjectileNewScorcher",         EEex::ProjectileType::CProjectileNewScorcher         });
	registerProjVFTableType(TEXT("CProjectileScorcher::VFTable"),      { "CProjectileScorcher",            EEex::ProjectileType::CProjectileScorcher            });
	registerProjVFTableType(TEXT("CProjectileSegment::VFTable"),       { "CProjectileSegment",             EEex::ProjectileType::CProjectileSegment             });
	registerProjVFTableType(TEXT("CProjectileSkyStrike::VFTable"),     { "CProjectileSkyStrike",           EEex::ProjectileType::CProjectileSkyStrike           });
	registerProjVFTableType(TEXT("CProjectileSkyStrikeBAM::VFTable"),  { "CProjectileSkyStrikeBAM",        EEex::ProjectileType::CProjectileSkyStrikeBAM        });
	registerProjVFTableType(TEXT("CProjectileSpellHit::VFTable"),      { "CProjectileSpellHit",            EEex::ProjectileType::CProjectileSpellHit            });
	registerProjVFTableType(TEXT("CProjectileTravelDoor::VFTable"),    { "CProjectileTravelDoor",          EEex::ProjectileType::CProjectileTravelDoor          });
}

int getExtendedStatField(C2DArray* pXStats2DA, const char* name, int id, const char* field, int def, int& pVal) {

	const CString *const strVal = pXStats2DA->GetAt(field, name);

	if (strcmp(strVal->m_pchData, "*") == 0) {
		pVal = def;
		return true;
	}

	int val;
	if (!parseInt(strVal->m_pchData, val)) {
		FPrint("[!][EEex.dll] X-STATS.2DA - Invalid %s(#%d) %s value: \"%s\"\n", name, id, field, strVal->m_pchData);
		return false;
	}

	pVal = val;
	return true;
}

void initStats() {

	EngineVal<CAIIdList> pStatsIDS{};
	pStatsIDS->LoadList("STATS", false);

	EngineVal<C2DArray> pXStats2DA{};
	{
		const CResRef resref{"X-STATS"};
		pXStats2DA->Load(&resref);
	}

	for (const auto* node = pStatsIDS->m_idList.m_pNodeHead; node != nullptr; node = node->pNext) {

		CAIId *const pId = node->data;
		const int id = pId->m_id;

		if (id < FIRST_EXTENDED_STAT_ID) {
			continue;
		}

		const char *const name = pId->m_line.m_pchData;

		int min;
		if (!getExtendedStatField(pXStats2DA, name, id, "MIN", INT_MIN, min)) {
			continue;
		}

		int max;
		if (!getExtendedStatField(pXStats2DA, name, id, "MAX", INT_MAX, max)) {
			continue;
		}

		int def;
		if (!getExtendedStatField(pXStats2DA, name, id, "DEFAULT", 0, def)) {
			continue;
		}

		exStatInfoMap.try_emplace(id, min, max, def);
	}
}

template<typename out_type>
DWORD getLuaProc(const char* name, out_type& out) {
	if (out = reinterpret_cast<out_type>(GetProcAddress(luaLibrary(), name)); out == 0) {
		DWORD lastError = GetLastError();
		FPrint("[!][EEex.dll] getLuaProc() - GetProcAddress() failed (%d) to find Lua function \"%s\", the game will probably crash\n", lastError, name);
		return lastError;
	}
	return 0;
}

void EEex::InitEEex() {

	initScriptFolder();
	initFunctionNames();
	initProjectileMutator();
	initTimeUtil();
	initUncapFPS();

	EEex::Actionbar_SuppressingListeners = false;
	EEex::Menu_LuaHook_BeforeListRenderingItem_Enabled = false;
	EEex::Opcode_LuaHook_AfterListsResolved_Enabled = false;
	EEex::Opcode_LuaHook_DeferredAfterListsResolved_Enabled = false;
	EEex::Projectile_LuaHook_GlobalMutators_Enabled = false;
	EEex::Sprite_LuaHook_CheckBlockWeaponHit_Enabled = false;
	EEex::StutterDetector_Enabled = false;
}
