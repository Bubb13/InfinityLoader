dofile("il_check.lua")
check("override_wins", function() error("scripts/EEex_Main.lua ran instead of override/") end)
done()
