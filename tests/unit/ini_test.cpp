// Golden behaviour of the INI wrappers. On Windows they are the Win32 profile API, so this records what the
// loader's INI files mean today; Phase 3's portable reader must pass the same table.
#include "infinity_loader_common_api.h"
#include "unit.h"

#include <filesystem>
#include <fstream>
#include <string>

static const char FIXTURE[] =
	"[General]\n"
	"Plain=value\n"
	"  Spaced   =   padded value   \n"
	"Quoted=\"  keep inner spaces  \"\n"
	"Inline=value ; not a comment\n"
	"Empty=\n"
	"Dup=first\n"
	"Dup=second\n"
	"Number=123\n"
	"Negative=-42\n"
	"Bad=12x\n"
	"True=1\n"
	"False=0\n"
	"Crlf=value\r\n"
	"\n"
	"[  Other Section  ]\n"
	"Key=other\n";

static String path() {
	return std::filesystem::absolute(TEXT("il_unit.ini")).native(); // the profile API reads relative paths from %WINDIR%
}

static String str(const TCHAR* section, const TCHAR* key, bool* filledOut = nullptr) {
	String out; bool filled = false;
	GetINIStr(path(), section, key, out, filled);
	if (filledOut) *filledOut = filled;
	return filled ? out : TEXT("<unset>");
}

static void all() {
	// GetINIStr reads the Proton flag from the mapped memory, which the loader creates before any INI read.
	HANDLE mappedMemoryHandle;
	SharedStateMappedMemory mappedMemory;
	if (CreateMappedMemory(mappedMemoryHandle, mappedMemory)) {
		CHECK("create_mapped_memory", false);
		return;
	}
	std::ofstream(std::filesystem::path(path()), std::ios::binary) << FIXTURE;

	CHECK("plain", str(TEXT("General"), TEXT("Plain")) == TEXT("value"));
	CHECK("case_insensitive", str(TEXT("gEnErAl"), TEXT("PLAIN")) == TEXT("value"));
	CHECK("whitespace_trimmed", str(TEXT("General"), TEXT("Spaced")) == TEXT("padded value"));
	CHECK("quotes_stripped", str(TEXT("General"), TEXT("Quoted")) == TEXT("  keep inner spaces  "));
	CHECK("no_inline_comments", str(TEXT("General"), TEXT("Inline")) == TEXT("value ; not a comment"));
	CHECK("duplicate_key_first_wins", str(TEXT("General"), TEXT("Dup")) == TEXT("first"));
	CHECK("crlf_stripped", str(TEXT("General"), TEXT("Crlf")) == TEXT("value"));
	CHECK("section_name_trimmed", str(TEXT("Other Section"), TEXT("Key")) == TEXT("other"));

	bool filled = true;
	str(TEXT("General"), TEXT("Empty"), &filled);
	CHECK("empty_value_is_unset", !filled);
	str(TEXT("General"), TEXT("Missing"), &filled);
	CHECK("missing_key_is_unset", !filled);

	String def;
	GetINIStrDef(path(), TEXT("General"), TEXT("Missing"), TEXT("dflt"), def);
	CHECK("str_def_missing", def == TEXT("dflt"));
	GetINIStrDef(std::filesystem::absolute(TEXT("il_unit_missing.ini")).native(), TEXT("General"), TEXT("Plain"), TEXT("dflt"), def);
	CHECK("str_def_missing_file", def == TEXT("dflt"));

	uintptr_t u = 0;
	CHECK("uintptr", !GetINIUIntPtrDef(path(), TEXT("General"), TEXT("Number"), 7, u) && u == 123);
	CHECK("uintptr_def", !GetINIUIntPtrDef(path(), TEXT("General"), TEXT("Missing"), 7, u) && u == 7);
	CHECK("uintptr_invalid_is_error", GetINIUIntPtrDef(path(), TEXT("General"), TEXT("Bad"), 7, u) && u == 7);
	long long ll = 0;
	CHECK("longlong_negative", !GetINILongLong(path(), TEXT("General"), TEXT("Negative"), ll, filled) && filled && ll == -42);
	bool b = false;
	CHECK("bool_true", !GetINIBoolDef(path(), TEXT("General"), TEXT("True"), false, b) && b);
	CHECK("bool_false", !GetINIBoolDef(path(), TEXT("General"), TEXT("False"), true, b) && !b);

	CHECK("section_exists", INISectionExists(path(), TEXT("general")));
	CHECK("section_exists_trimmed", INISectionExists(path(), TEXT("Other Section")));
	CHECK("section_missing", !INISectionExists(path(), TEXT("Nope")));

	const String longValue(3000, TCHAR{ 'x' }); // past GetINIStr's 1024-char stack buffer
	CHECK("set_long", SetINIStr(path(), TEXT("General"), TEXT("Long"), longValue) == 0);
	CHECK("get_long", str(TEXT("General"), TEXT("Long")) == longValue);
	CHECK("set_new_section", SetINILongLong(path(), TEXT("Auto-Generated"), TEXT("Time"), 1234567890123LL) == 0);
	CHECK("get_new_section", GetINILongLong(path(), TEXT("Auto-Generated"), TEXT("Time"), ll, filled) == 0 && ll == 1234567890123LL);
	CHECK("set_overwrite", SetINIStr(path(), TEXT("General"), TEXT("Plain"), TEXT("changed")) == 0
		&& str(TEXT("General"), TEXT("Plain")) == TEXT("changed"));
	CHECK("write_keeps_other_lines", str(TEXT("General"), TEXT("Quoted")) == TEXT("  keep inner spaces  ")
		&& str(TEXT("Other Section"), TEXT("Key")) == TEXT("other") && str(TEXT("General"), TEXT("Dup")) == TEXT("first"));
}

UNIT_MAIN(all)
