// White-box tests of InfinityLoaderDLL's pattern helpers: including the .cpp reaches its static functions.
#include "ini_util.cpp"
#include "infinity_loader_common_shared_dll_memory.cpp" // defines sharedState, which ini_util.cpp references
#include "unit.h"

#include <cstring>
#include <filesystem>
#include <fstream>
#include <vector>

// protection_util.cpp needs a live shared state. The ops tests only count the calls.
static int g_protectionCalls = 0;
void disableCodeProtection() { ++g_protectionCalls; }
void enableCodeProtection() { ++g_protectionCalls; }

static std::vector<unsigned char> decode(const TCHAR* s, bool& ok, String& err) {
	std::list<PatternByteEntry> list;
	ok = decodeByteString(s, list, err);
	std::vector<unsigned char> out;
	for (auto& e : list) out.push_back(e.isWild ? 0xFF : e.byte); // 0xFF never appears below unless wild
	return out;
}

static void testDecode() {
	bool ok; String err;
	CHECK("decode_hex_both_cases", (decode(TEXT("0aB1fE"), ok, err) == std::vector<unsigned char>{ 0x0A, 0xB1, 0xFE }) && ok);
	std::list<PatternByteEntry> list;
	CHECK("decode_wildcard", decodeByteString(TEXT("01??02"), list, err) && list.size() == 3
		&& std::next(list.begin())->isWild && !list.front().isWild);
	decode(TEXT("012"), ok, err);
	CHECK("decode_odd_length", !ok && err == TEXT("Length zero / not even"));
	decode(TEXT(""), ok, err);
	CHECK("decode_empty", !ok);
	decode(TEXT("0G"), ok, err);
	CHECK("decode_bad_char", !ok && err == TEXT("Invalid hex character: 'G'"));
	decode(TEXT("?0"), ok, err);
	CHECK("decode_half_wildcard", !ok && err == TEXT("Invalid hex character: '?'"));
}

static bool find(unsigned char* buf, DWORD size, const TCHAR* pattern, uintptr_t& at) {
	std::list<PatternByteEntry> list; String err;
	return decodeByteString(pattern, list, err) && findByteList(buf, size, list, at);
}

static void testFind() {
	unsigned char buf[16] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 };
	uintptr_t at = 0;
	CHECK("find_start", find(buf, 16, TEXT("0102"), at) && at == (uintptr_t)buf);
	CHECK("find_middle", find(buf, 16, TEXT("0708"), at) && at == (uintptr_t)(buf + 6));
	CHECK("find_end", find(buf, 16, TEXT("0F10"), at) && at == (uintptr_t)(buf + 14));
	CHECK("find_wildcard", find(buf, 16, TEXT("05??07"), at) && at == (uintptr_t)(buf + 4));
	CHECK("find_miss", !find(buf, 16, TEXT("0201"), at));
	// A match must end inside the section. buf goes on past the 8-byte section, so an over-read is harmless here.
	CHECK("find_stays_in_section", !find(buf, 8, TEXT("0809"), at));
}

static void testAlias() {
	String exe = TEXT("game.exe");
	CHECK("alias_empty_list", resolveAliasTarget(TEXT(""), exe) == 0 && exe == TEXT("game.exe"));
	CHECK("alias_hit", resolveAliasTarget(TEXT("other.exe:x,game.exe:bg2"), exe) == 0 && exe == TEXT("bg2"));
	exe = TEXT("game.exe");
	CHECK("alias_miss", resolveAliasTarget(TEXT("other.exe:x"), exe) == 0 && exe == TEXT("game.exe"));
	CHECK("alias_no_colon", resolveAliasTarget(TEXT("a"), exe) == (DWORD)-1 && exe == TEXT("game.exe"));
	CHECK("alias_two_colons", resolveAliasTarget(TEXT("a:b:c"), exe) == (DWORD)-1);
}

static bool ops(const TCHAR* operations, uintptr_t& address) {
	return handlePatternOperations(TEXT("IL_Unit"), operations, address);
}

static void testOperations() {
#pragma pack(push, 1)
	struct { int8_t b; int16_t s; int32_t d; int64_t q; int32_t disp; unsigned char bytes[4]; } m =
		{ -2, -300, -40, -5000000000LL, -17, { 1, 2, 3, 4 } };
#pragma pack(pop)
	const uintptr_t base = (uintptr_t)&m;
	uintptr_t a;

	a = base; CHECK("op_add", ops(TEXT("ADD 20, ADD -20"), a) && a == base);
	a = base; CHECK("op_read_byte_signed", ops(TEXT("READ BYTE"), a) && (intptr_t)a == -2);
	a = base + 1; CHECK("op_read_short_signed", ops(TEXT("READ SHORT"), a) && (intptr_t)a == -300);
	a = base + 3; CHECK("op_read_dword_signed", ops(TEXT("READ DWORD"), a) && (intptr_t)a == -40);
	a = base + 7; CHECK("op_read_qword", ops(TEXT("READ QWORD"), a) && (intptr_t)a == -5000000000LL);
	// RIP-relative: the end of the 4-byte disp field (base + 19) plus disp (-17) is base + 2.
	a = base + 15; CHECK("op_push_add_rip_relative", ops(TEXT("PUSH, READ DWORD, ADD, ADD 4"), a) && a == base + 2);

	a = base; CHECK("op_write_byte", ops(TEXT("WRITE BYTE -1"), a) && m.b == -1 && a == base);
	a = base + 1; CHECK("op_write_short", ops(TEXT("WRITE SHORT 1234"), a) && m.s == 1234);
	a = base + 3; CHECK("op_write_dword", ops(TEXT("WRITE DWORD -7"), a) && m.d == -7);
	a = base + 7; CHECK("op_write_qword", ops(TEXT("WRITE QWORD 4294967296"), a) && m.q == 4294967296LL);
	a = base + 19; CHECK("op_write_bytes_wildcards", ops(TEXT("WRITE BYTES AA??CC??"), a)
		&& std::memcmp(m.bytes, "\xAA\x02\xCC\x04", 4) == 0);

	g_protectionCalls = 0;
	a = base; CHECK("op_code_protection", ops(TEXT("DISABLE_CODE_PROTECTION, ENABLE_CODE_PROTECTION"), a)
		&& g_protectionCalls == 2);

	a = base; CHECK("op_stack_underflow", !ops(TEXT("ADD"), a));
	a = base; CHECK("op_bad_operation", !ops(TEXT("MUL 2"), a));
	a = base; CHECK("op_bad_read_size", !ops(TEXT("READ WORD"), a));
	a = base; CHECK("op_bad_add_arg", !ops(TEXT("ADD x"), a));
	a = base; CHECK("op_bad_arg_count", !ops(TEXT("READ"), a));
	a = base + 19; CHECK("op_write_bytes_bad_hex_fails", !ops(TEXT("WRITE BYTES ZZ"), a));
}

#ifdef _WIN32 // CACHED_ADDRESS(ES)_KEY, as narrow literals for the fixture
#define CACHED "CachedAddress"
#define CACHED_LIST "CachedAddresses"
#else
#define CACHED "CachedOffset"
#define CACHED_LIST "CachedOffsets"
#endif

static const char PATTERNS[] =
	"[Value]\nValue=4096\n"
	"[Values]\nType=LIST\nValues=1,2,3\n"
	"[BadType]\nType=MAP\nPattern=CAFE\n"
	"[BadHex]\nPattern=CAFG\n"
	"[Missing]\nPattern=FFFFFFFF\n"
	"[Single]\nPattern=CAFE\nOperations=ADD 2\n"
	"[List]\nType=LIST\nPattern=DEC0AD0B\n"
	"[Cached]\n" CACHED "=1234\nPattern=FFFFFFFF\n"
	"[CachedList]\nType=LIST\n" CACHED_LIST "=5,6\nPattern=FFFFFFFF\n"
	"[NoCache]\nNoCache=1\n" CACHED "=1234\nPattern=CAFE\n"
	"[Unsupported]\nUnsupported=1\nPattern=FFFFFFFF\n"
	"[Switch]\nExeSwitch=1\nExeSwitchAlias=game.exe:g\n"
	"[!ExeSwitch-g-Switch]\nValue=77\n"
	"[BadAlias]\nExeSwitch=1\nExeSwitchAlias=nocolon\n"
#ifndef _WIN32 // Symbol= reads this exe's own symbol table
	"[Ambiguous]\nSymbol=il::X::~X()\n"
	"[Mangled]\nSymbol=_ZN2il1XD0Ev\n"
#endif
	;

#ifndef _WIN32
// The deleting (D0) and complete (D1) destructor both demangle to il::X::~X(); different bodies keep them apart
extern "C" void ilDtorDeleting() __asm__("_ZN2il1XD0Ev");
extern "C" void ilDtorComplete() __asm__("_ZN2il1XD1Ev");
extern "C" __attribute__((noinline)) void ilDtorDeleting() { asm volatile(""); }
extern "C" __attribute__((noinline)) void ilDtorComplete() { ilDtorDeleting(); }
#endif

static std::vector<uintptr_t> listOf(PatternValueHandle h) {
	std::vector<uintptr_t> out;
	sharedState.IteratePatternList(h, [&](uintptr_t a) { out.push_back(a); return false; });
	return out;
}

// findINICategoryPattern end to end, against a fake 64-byte .text and an INI of the cases the loader reads.
static void testFindPattern() {
	HANDLE mappedMemoryHandle;
	SharedStateMappedMemory mappedMemory;
	if (CreateMappedMemory(mappedMemoryHandle, mappedMemory) || CreateSharedState(mappedMemory, sharedState)) {
		CHECK("create_shared_state", false);
		return;
	}
	exeNameForPatterns = TEXT("game.exe");

	// The section is text[0..64). The LIST magic sits at 8 and 40, and once more at 70: outside the section,
	// but inside text, so an over-read finds it without leaving the buffer.
	static unsigned char text[128] = {};
	for (const int at : { 8, 40, 70 }) std::memcpy(text + at, "\xDE\xC0\xAD\x0B", 4);
	text[20] = 0xCA;
	text[21] = 0xFE;
	const uintptr_t base = (uintptr_t)text;

	const String ini = std::filesystem::absolute(TEXT("il_patterns.ini")).native();
	std::ofstream(std::filesystem::path(ini), std::ios::binary) << PATTERNS;
	auto find = [&](const TCHAR* name, PatternValueHandle& h) { return findINICategoryPattern(text, 64, ini, name, h); };
	PatternValueHandle h = nullptr;

	CHECK("pattern_value", find(TEXT("Value"), h) == 0 && sharedState.GetSinglePatternValue(h) == 4096);
	CHECK("pattern_values", find(TEXT("Values"), h) == 0 && (listOf(h) == std::vector<uintptr_t>{ 1, 2, 3 }));
	CHECK("pattern_bad_type", find(TEXT("BadType"), h) != 0);
	CHECK("pattern_bad_hex", find(TEXT("BadHex"), h) != 0);
	CHECK("pattern_missing", find(TEXT("Missing"), h) != 0);
	CHECK("pattern_unsupported", find(TEXT("Unsupported"), h) == 0
		&& sharedState.GetPatternValue(TEXT("Unsupported"), h) == PatternValueType::INVALID);
	CHECK("pattern_exe_switch_alias", find(TEXT("Switch"), h) == 0 && sharedState.GetSinglePatternValue(h) == 77);
	CHECK("pattern_bad_alias", find(TEXT("BadAlias"), h) != 0);
#ifndef _WIN32
	ilDtorComplete(); // a call keeps --gc-sections from dropping D1, which would leave the name unambiguous
	CHECK("symbol_ambiguous_refused", find(TEXT("Ambiguous"), h) != 0);
	CHECK("symbol_mangled", find(TEXT("Mangled"), h) == 0 && sharedState.GetSinglePatternValue(h) == (uintptr_t)ilDtorDeleting);
#endif

	attemptUseCached = false;
	uintptr_t cached = 0;
	CHECK("pattern_single_ops", find(TEXT("Single"), h) == 0 && sharedState.GetSinglePatternValue(h) == base + 22);
#ifdef _WIN32
	CHECK("pattern_single_cached", !GetINIUIntPtrDef(ini, TEXT("Single"), CACHED_ADDRESS_KEY, 0, cached)
		&& cached == base + 22);
#else
	// This shared state has no image (ImageBase() 0), so text lies outside it and isn't cached; e2e covers the rest
	CHECK("pattern_single_not_cached", !GetINIUIntPtrDef(ini, TEXT("Single"), CACHED_ADDRESS_KEY, 0, cached) && cached == 0);
#endif
	CHECK("pattern_list_found", find(TEXT("List"), h) == 0 && !listOf(h).empty() && listOf(h)[0] == base + 8);
	CHECK("list_stays_in_section", (listOf(h) == std::vector<uintptr_t>{ base + 8, base + 40 }));
	String cachedList;
#ifdef _WIN32
	CHECK("pattern_list_cached", !GetINIStrDef(ini, TEXT("List"), CACHED_ADDRESSES_KEY, TEXT(""), cachedList)
		&& cachedList.starts_with(UIntPtrToDecStr(base + 8) + TEXT(",")));
#else
	CHECK("pattern_list_not_cached", !GetINIStrDef(ini, TEXT("List"), CACHED_ADDRESSES_KEY, TEXT(""), cachedList) && cachedList.empty());
#endif

	attemptUseCached = true;
	CHECK("pattern_from_cache", find(TEXT("Cached"), h) == 0 && sharedState.GetSinglePatternValue(h) == 1234);
	CHECK("pattern_list_from_cache", find(TEXT("CachedList"), h) == 0 && (listOf(h) == std::vector<uintptr_t>{ 5, 6 }));
	CHECK("pattern_no_cache", find(TEXT("NoCache"), h) == 0 && sharedState.GetSinglePatternValue(h) == base + 20
		&& !GetINIUIntPtrDef(ini, TEXT("NoCache"), CACHED_ADDRESS_KEY, 0, cached) && cached == 1234);
}

static void all() {
	testDecode();
	testFind();
	testAlias();
	testOperations();
	testFindPattern();
}

UNIT_MAIN(all)
