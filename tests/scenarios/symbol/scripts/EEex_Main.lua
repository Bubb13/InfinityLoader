dofile("il_check.lua")
local map = EEex_GetPatternMap()

check("demangled", function() expect("sym", assert(map["IL_Sym"], "IL_Sym missing")) end)
check("c_name", function() expect("sym_c", assert(map["IL_SymC"], "IL_SymC missing")) end)
check("operations", function() assert(map["IL_SymOps"] == map["IL_Sym"] + 1, tostring(map["IL_SymOps"])) end)
check("dlsym_fallback", function() expect("fclose", assert(map["IL_Libc"], "IL_Libc missing")) end)

done()
