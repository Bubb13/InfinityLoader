local addr = EEex_GetPatternMap()["IL_E2E_Marker"]
local f = assert(io.open("result.txt", "w"))
f:write(addr and string.format("OK\n%.0f\n", addr) or "MISSING\n")
f:close()
