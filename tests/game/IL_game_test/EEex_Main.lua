-- Runs at the game's bootstrapLua(). The game's Lua has no io library, so results are `IL_GAME` lines in il.log.
local function check(name, fn)
	local ok, err = pcall(fn)
	print(ok and ("IL_GAME PASS " .. name) or ("IL_GAME FAIL " .. name .. ": " .. tostring(err)))
end

check("open_luabindings", function() EEex_OpenLuaBindings("LuaBindings") end)
check("open_eeex", function() EEex_OpenLuaBindings("EEex") end)

check("layouts", function()
	assert(CGameSprite.sizeof == 0x5370, CGameSprite.sizeof)
	assert(CDerivedStats.sizeof == 0xca0, CDerivedStats.sizeof)
end)

check("patterns", function()
	local map = EEex_GetPatternMap()
	for _, name in ipairs({ "CRes::Demand", "g_pBaldurChitin", "Hardcoded_InternalPatchLocation",
		"Hardcoded_InternalLuaState", "Hook-SDL_GL_SwapWindow()-Call" }) do
		assert(map[name], name)
	end
end)

-- GetAtOffset(1) is `movswl 0x4(%rdi),%eax`: MSVC's 32-bit long, which a 64-bit read turns into 4294967291
check("long_return", function()
	local stats = EEex_NewUD("CDerivedStats")
	EEex_MemsetUD(stats, 0, CDerivedStats.sizeof)
	stats.m_nMaxHitPoints = -5
	local got = stats:GetAtOffset(1)
	EEex_FreeUD(stats)
	assert(got == -5, got)
end)

check("debug_window", function() EEex.OpenDebugWindow() end)

print("IL_GAME DONE")
