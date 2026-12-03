-- Copied into every scenario dir; scripts start with dofile("il_check.lua"). run_e2e.py reads result.txt:
-- one PASS/FAIL line per check, EXPECT lines it compares with target.txt, and DONE once the script got to the end.
local out = assert(io.open("result.txt", "a"))

local function line(s)
	out:write(s, "\n")
	out:flush()
end

function check(name, fn)
	local ok, err = pcall(fn)
	line(ok and ("PASS " .. name) or ("FAIL " .. name .. ": " .. tostring(err)))
end

function expect(key, value)
	line(("EXPECT %s %s"):format(key, type(value) == "number" and ("%.0f"):format(value) or tostring(value)))
end

function done()
	line("DONE")
	out:close()
end

function libname(base)
	return package.config:sub(1, 1) == "\\" and base .. ".dll" or "lib" .. base .. ".so"
end
