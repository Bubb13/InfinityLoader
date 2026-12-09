dofile("il_check.lua")
expect("winmain_ret", 12345) -- the WinMain hook kept the hooked call's return value
done()
