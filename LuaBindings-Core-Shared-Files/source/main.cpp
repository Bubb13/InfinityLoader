
#include "Baldur_generated.h"
#include "EEexLua_generated.h"

#ifdef _WIN32
#define BINDINGS_EXPORT // the .def file exports them
#else
#define BINDINGS_EXPORT extern "C" EXPORT // InfinityLoaderDLL dlsym()s them by name
#endif

static void exportPattern(const String& name, void* value) {

	PatternValueHandle handle;
	if (sharedState().GetOrCreatePatternValue(name, PatternValueType::SINGLE, handle)) {
		FPrintT(TEXT("[!][LuaBindings-v2.6.6.0.dll] exportPattern() - [%s].Type must be SINGLE\n"), name.c_str());
		return;
	}

	sharedState().SetSinglePatternValue(handle, value);
}

// Ugly hack to get a member-function pointer. Itanium member pointers are {ptr, adj}: the first 8 bytes are the
// code address only for non-virtual members, which all of these are.
template<typename T>
static constexpr void* getMemberPtr(T func) {
	return reinterpret_cast<void*&>(func);
}

static void exportPatterns() {
	exportPattern(TEXT("CGameSprite::MakeLocal"), getMemberPtr(&CGameSprite::MakeLocal));
}

BINDINGS_EXPORT void __stdcall InitBindings(SharedState argSharedState) {
	sharedState() = argSharedState;
	InitBindingsInternal();
	exportPatterns();
}

BINDINGS_EXPORT void __stdcall OpenBindings() {

	InitLuaBindingsCommon(sharedState());

	// Export lua bindings
	OpenBindingsInternal(luaState());
}
