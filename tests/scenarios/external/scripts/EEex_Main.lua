dofile("il_check.lua")

check("marker_resolved", function()
	expect("il_marker", assert(EEex_GetPatternMap()["IL_E2E_Marker"], "IL_E2E_Marker missing from the pattern map"))
end)

done()
