dofile("il_check.lua")
local map = EEex_GetPatternMap()
expect("il_marker", map["IL_Switch"])
expect("malloc", map["IL_SwitchAlias"])

done()
