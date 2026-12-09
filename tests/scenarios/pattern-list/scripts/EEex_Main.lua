dofile("il_check.lua")
local list = EEex_GetPatternMap()["IL_List"]

check("three_hits_in_text", function()
	assert(type(list) == "table", "IL_List missing")
	assert(list[0] == 3, ("expected 3 hits, got %s"):format(tostring(list[0])))
end)

for i = 1, 3 do
	expect("list" .. i, list and list[i])
end

done()
