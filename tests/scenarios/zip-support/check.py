import zipfile

MAIN = '''dofile("il_check.lua")
check("main_from_zip", function() end)
check("dlc_zip_extracted", function()
	EEex_DoFile("il_dlc")
	assert(il_dlc_ran == true)
end)
done()
'''


def setup(d):
    # EEZipSupport extracts <ScriptFolder>/<file> entries of <game>/*.zip and <game>/dlc/*.zip into override/.
    with zipfile.ZipFile(d / "mod.zip", "w") as z:
        z.writestr("scripts/EEex_Main.lua", MAIN)
        z.writestr("scripts/sub/il_nested.lua", "-- in a subdir: not extracted")
        z.writestr("other/il_outside.lua", "-- outside the script folder: not extracted")
    (d / "dlc").mkdir()
    with zipfile.ZipFile(d / "dlc" / "d.zip", "w") as z:
        z.writestr("scripts/il_dlc.lua", "il_dlc_ran = true")


def check(d, env):
    # Lowercased: a case-folding game partition (the Deck's /mnt/modbox) may store the names lowercase
    got = sorted(p.name.lower() for p in (d / "scripts" / "override").iterdir())
    return [] if got == ["eeex_main.lua", "il_dlc.lua"] else [f"override/ holds {got}"]
