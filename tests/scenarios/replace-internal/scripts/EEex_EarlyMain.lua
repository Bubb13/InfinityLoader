dofile("il_check.lua")
-- Runs at injection time on the external (LuaJIT) state, before il_target_lua52's main().

check("early_before_target_start", function()
	assert(not io.open("before_patch.txt"), "before_patch.txt already exists")
end)
il_early_ran = true
