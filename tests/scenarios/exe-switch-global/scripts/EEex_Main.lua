dofile("il_check.lua")
local map = EEex_GetPatternMap()
expect("il_marker", map["IL_Global"])
expect("free", map["IL_Chained"])

done()
