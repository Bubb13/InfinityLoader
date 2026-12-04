dofile("il_check.lua")

local callbackRan = false
check("open_bindings", function()
	EEex_OpenLuaBindings("LuaBindings", function() callbackRan = true end) -- v2.7.3.0/LuaBindings.dll
end)
check("callback_ran", function() assert(callbackRan) end)
check("class_global", function() assert(type(CGameSprite) == "table", type(CGameSprite)) end)
check("exported_pattern", function() assert(EEex_GetPatternMap()["CGameSprite::MakeLocal"]) end)

check("userdata_fields", function()
	local pt = EEex_NewUD("CPoint")
	pt.x, pt.y = 3, -4
	assert(pt.x == 3 and pt.y == -4 and EEex_GetUT(pt) == "CPoint")
	local ptr = EEex_UDToPtr(pt)
	assert(EEex_Read32(ptr + CPoint[".offsetof"].y) == -4)
	assert(EEex_PtrToUD(ptr, "CPoint").x == 3 and EEex_CastUD(pt, "CPoint").y == -4)
	local ref = pt.reference_x -- a Primitive<int> aliasing pt.x
	ref.value = 9
	assert(pt.x == 9 and EEex_GetUT(ref) == "Primitive<int>")
	assert(EEex_LightUDToPtr(EEex_UDToLightUD(pt)) == ptr)
	EEex_MemsetUD(pt, 0, CPoint.sizeof)
	assert(pt.x == 0 and pt.y == 0)
	EEex_FreeUD(pt)
end)
check("userdata_baseclass", function()
	local rect = EEex_NewUD("CRect")
	rect.left = 5 -- a tagRECT field, found through the base class
	assert(rect.left == 5)
	local meta = EEex_GetUTBaseclassMetadata(getmetatable(rect))
	assert(meta and meta[1].mt == getmetatable(rect) and meta[2] and meta[2].offset == 0)
	EEex_FreeUD(rect)
end)
check("userdata_nil", function()
	assert(EEex_PtrToUD(0, "CPoint") == nil and EEex_CastUD(nil, "CPoint") == nil)
	assert(EEex_UDToPtr(nil) == nil and EEex_LightUDToPtr(nil) == nil and type(NULL_PTR) == "userdata")
end)

done()
