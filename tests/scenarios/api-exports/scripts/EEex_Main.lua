dofile("il_check.lua")
-- The Hardcoded_* pattern values are C entry points for extenders. Call each through a JIT stub.
local map = EEex_GetPatternMap()
local slot = EEex_Malloc(16)
local dec = EEex_ToDecimalString
-- Win64 passes integer args in rcx, rdx, r8; SysV (Linux, where package.config's separator is '/') in rdi, rsi, rdx
local args = package.config:sub(1, 1) == "/" and { "rdi", "rsi", "rdx" } or { "rcx", "rdx", "r8" }

-- Calls Hardcoded_<name>(...) with up to three integer args. Returns its result and this state's lua_State*.
local function callExport(name, ...)
	local fn = assert(map["Hardcoded_" .. name], name)
	local asm = { "mov rax, " .. dec(slot), "mov qword ptr [rax+8], " .. args[1], "sub rsp, 40" }
	for i, arg in ipairs({ ... }) do
		asm[#asm + 1] = ("mov %s, %s"):format(args[i], dec(arg))
	end
	for _, line in ipairs({ "mov rax, " .. dec(fn), "call rax", "mov rcx, " .. dec(slot), "mov qword ptr [rcx], rax",
		"xor eax, eax", "add rsp, 40", "ret" }) do
		asm[#asm + 1] = line
	end
	EEex_ExposeToLua(assert(EEex_JIT(table.concat(asm, "\n") .. "\n")), "il_call_export")
	il_call_export()
	return EEex_ReadU64(slot), EEex_ReadU64(slot + 8)
end

check("get_lua_state", function()
	local ret, L = callExport("getLuaState")
	assert(L ~= 0 and ret == L)
end)
check("do_lua_file", function()
	local _, L = callExport("getLuaState")
	callExport("doLuaFile", L, EEex_WriteStringAuto("il_helper"))
	assert(il_helper_ran == true)
end)
check("log", function() callExport("log", EEex_WriteStringAuto("IL-E2E-LOG-EXPORT\n")) end)
check("log_v", function() callExport("logV", EEex_WriteStringAuto("IL-E2E-LOGV %s %d\n"), EEex_WriteStringAuto("abc"), 7) end)
check("new_lua_state", function()
	local L2, L = callExport("newLuaState")
	assert(L2 ~= 0 and L2 ~= L)
end)

done()
