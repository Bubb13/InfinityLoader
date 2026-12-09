dofile("il_check.lua")
local map = EEex_GetPatternMap()

check("value", function() assert(map["IL_Value"] == 4096, tostring(map["IL_Value"])) end)
check("values", function()
	local v = assert(map["IL_Values"], "IL_Values missing")
	assert(v[0] == 3 and v[1] == 1 and v[2] == 2 and v[3] == 3)
end)
check("unsupported_absent", function() assert(map["IL_Unsupported"] == nil) end)

done()
