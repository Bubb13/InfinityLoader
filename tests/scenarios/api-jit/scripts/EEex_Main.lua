dofile("il_check.lua")
local slot = EEex_Malloc(8)
EEex_WriteU64(slot, 0)
-- ABI-neutral: touches no argument register, returns 0 Lua results.
local asm = ("mov rax, %s\nmov qword ptr [rax], 42\nxor eax, eax\nret\n"):format(EEex_ToDecimalString(slot))

check("jit_expose_call", function()
	local code = assert(EEex_JIT(asm), "EEex_JIT failed")
	EEex_ExposeToLua(code, "il_jitted")
	il_jitted()
	assert(EEex_ReadU64(slot) == 42)
	assert(EEex_CFunctionToPointer(il_jitted) == code)
end)
check("jit_get_size", function()
	assert(EEex_JITGetSize(0, "nop\nnop\nret\n") == 3)
end)
check("jit_at_code_page", function()
	local page, size = EEex_AllocCodePageInternal()
	assert(page and size and size > 0, "AllocCodePageInternal failed")
	assert(math.abs(page - EEex_GetImageBase()) < 2^31, "page not within 2 GB of the image")
	EEex_WriteU64(slot, 0)
	EEex_JITAtInternal(page, function(n) assert(n <= size) end, asm) -- nil: keep this address
	EEex_ExposeToLua(page, "il_jitted_at")
	il_jitted_at()
	assert(EEex_ReadU64(slot) == 42)
end)
check("code_protection", function()
	local marker = assert(EEex_GetPatternMap()["IL_E2E_Marker"])
	EEex_DisableCodeProtection()
	EEex_Write8(marker + 15, 0) -- the magic's own terminator: rewrites the same value
	EEex_EnableCodeProtection()
	EEex_SetSegmentProtection(".text", 0x40) -- PAGE_EXECUTE_READWRITE
	EEex_Write8(marker + 15, 0)
	EEex_SetSegmentProtection(".text", 0x20) -- PAGE_EXECUTE_READ
	assert(EEex_ReadU8(marker + 15) == 0)
end)
expect("image_base", EEex_GetImageBase())

done()
