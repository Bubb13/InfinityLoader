// Stand-in for a game with Lua 5.2 linked in statically, for the INTERNAL and REPLACE_INTERNAL_WITH_EXTERNAL
// scenarios. Its .text marker gives the loader the game's lua_State (through &g_L), malloc/free and every Lua
// function LuaProvider52 needs; il_patch_site.asm is the call the loader hooks.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "lauxlib.h"
#include "lua.h"
#include "lualib.h"

#define U(p) ((unsigned long long)(uintptr_t)(p))

lua_State* g_L; // [Hardcoded_InternalLuaState] reads &g_L from the marker and dereferences it at hook time

uint64_t il_patch_site(void); // il_patch_site.asm

uint64_t il_after_lua_init(void) {
	return 12345; // the hook must hand this back to il_patch_site's caller untouched (rax)
}

#define X(name) void (*p_##name)(void);
struct marker {
	char magic[16];
	lua_State** state;
	void* (*m)(size_t);
	void (*f)(void*);
#include "il_lua52_funcs.h"
};
#undef X

// Offsets: magic 0, state 16, m 24, f 32, then function i at 40 + 8*i (run_e2e.py's lua52_db()).
#define X(name) (void (*)(void))name,
#ifdef _WIN32
#pragma section(".text", read, execute)
#define IL_TEXT __declspec(allocate(".text"))
#else
#define IL_TEXT __attribute__((section(".text.il_e2e,\"ax\",@progbits#"))) // see il_target.c
#endif
IL_TEXT const struct marker il_lua52_marker = { "IL-E2E-LUA52-1", &g_L, malloc, free,
#include "il_lua52_funcs.h"
};
#undef X

int main(void) {
	g_L = luaL_newstate();
	luaL_openlibs(g_L); // the loader doesn't open libraries in INTERNAL mode: the game does
	lua_pushinteger(g_L, 42);
	lua_setglobal(g_L, "il_target_global");

	// Lets the scripts tell "before the patch site" from "after it".
	FILE* before = fopen("before_patch.txt", "w");
	if (!before || fclose(before)) return 1;

	const uint64_t ret = il_patch_site();

	lua_getglobal(g_L, "il_from_main"); // set by Main.lua in INTERNAL mode, through the shared state
	const lua_Integer fromMain = lua_tointeger(g_L, -1);
	lua_pop(g_L, 1);

	FILE* out = fopen("target.txt", "w");
	if (!out) return 1;
	fprintf(out, "il_marker %llu\nmalloc %llu\nfree %llu\nafter_call_ret %llu\nmain_global %lld\n",
		U(&il_lua52_marker), U(malloc), U(free), (unsigned long long)ret, (long long)fromMain);
	return fclose(out) != 0;
}
