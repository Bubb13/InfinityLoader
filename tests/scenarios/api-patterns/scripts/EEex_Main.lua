dofile("il_check.lua")
local map = EEex_GetPatternMap()

check("write_through", function()
	map["IL_FromLua"] = 4242
	assert(map["IL_FromLua"] == 4242)
end)
check("hardcoded_exports", function()
	for _, name in ipairs({ "doLuaFile", "getLuaState", "initLuaState", "log", "logV", "newLuaState" }) do
		assert(map["Hardcoded_" .. name], "Hardcoded_" .. name .. " missing")
	end
end)

done()
