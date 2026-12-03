dofile("il_check.lua")
check("load_library_get_proc", function()
	-- The scenario's LuaLibrary: its exports are plain C names (the providers' are C++-mangled).
	local h = EEex_LoadLibrary(package.config:sub(1, 1) == "\\" and "lua51.dll" or "libluajit-5.1.so.2")
	assert(h and h ~= 0, "LoadLibrary failed")
	assert(EEex_GetProcAddressInternal(h, "lua_gettop") ~= 0)
	assert(EEex_GetProcAddressInternal(h, "IL_E2E_NoSuchExport") == 0)
end)
check("lua_library_proc", function()
	local p = EEex_GetLuaLibraryProc("lua_gettop")
	assert(p and p ~= 0)
end)

done()
