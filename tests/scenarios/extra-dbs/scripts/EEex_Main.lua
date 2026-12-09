dofile("il_check.lua")
local map = EEex_GetPatternMap()
expect("il_marker", map["IL_E2E_Marker"])
expect("free", map["IL_Extra"])

done()
