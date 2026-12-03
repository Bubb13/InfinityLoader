dofile("il_check.lua")
-- Runs on the target's own lua_State, from the hook after il_patch_site's call.

check("runs_on_game_state", function() assert(il_target_global == 42, tostring(il_target_global)) end)
check("runs_after_target_start", function() assert(io.open("before_patch.txt"), "before_patch.txt missing"):close() end)

local map = EEex_GetPatternMap()
expect("malloc", map["Hardcoded_malloc"])
expect("free", map["Hardcoded_free"])
expect("after_call_ret", 12345) -- the hook kept the hooked call's return value
il_from_main = 7 -- il_target_lua52 reads it back after the patch site
expect("main_global", 7)

done()
