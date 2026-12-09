dofile("il_check.lua")
-- Runs from the hook after il_patch_site's call, on the same external state as EarlyMain.

check("main_after_target_start", function() assert(io.open("before_patch.txt"), "before_patch.txt missing"):close() end)
check("same_state_as_early_main", function() assert(il_early_ran == true) end)
check("not_the_game_state", function() assert(il_target_global == nil) end)
expect("after_call_ret", 12345)

done()
