dofile("il_check.lua")

local callbackRan = false
check("open_bindings", function()
	EEex_OpenLuaBindings("LuaBindings", function() callbackRan = true end) -- v2.7.3.0/LuaBindings.dll
end)
check("callback_ran", function() assert(callbackRan) end)
check("class_global", function() assert(type(CGameSprite) == "table", type(CGameSprite)) end)
check("exported_pattern", function() assert(EEex_GetPatternMap()["CGameSprite::MakeLocal"]) end)

done()
