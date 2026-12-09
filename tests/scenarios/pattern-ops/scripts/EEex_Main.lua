dofile("il_check.lua")
local map = EEex_GetPatternMap()

local function equals(name, want)
	check(name, function()
		assert(map[name] == want, ("%s = %s, expected %s"):format(name, tostring(map[name]), tostring(want)))
	end)
end

equals("IL_ReadByte", -2)    -- sign-extended
equals("IL_ReadShort", -300) -- sign-extended
equals("IL_ReadDword", -40)  -- sign-extended
expect("il_marker", map["IL_Add"])
expect("malloc", map["IL_ReadQword"])
expect("il_marker", map["IL_RipRelative"])
check("write_reads_back", function()
	assert(EEex_ReadU32(map["IL_Write"]) == 1234)
	assert(EEex_ReadU8(map["IL_WriteBytes"]) == 0xAA and EEex_ReadU8(map["IL_WriteBytes"] + 1) == 2)
end)
expect("write_slot", 1234)
expect("bytes_slot", "aa02cc04")

done()
