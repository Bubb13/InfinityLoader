// White-box tests of InfinityLoaderDLL's pattern helpers: including the .cpp reaches its static functions.
#include "ini_util.cpp"
#include "infinity_loader_common_shared_dll_memory.cpp" // defines sharedState, which ini_util.cpp references
#include "unit.h"

#include <cstring>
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
	// The scan bounds the start, not the end, of a match: a pattern may run past the section. Here the bytes
	// after the section stay inside buf, so the over-read is visible but harmless.
	CHECK("find_straddling_end_matches_past_section", find(buf, 8, TEXT("0809"), at) && at == (uintptr_t)(buf + 7));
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

static void all() {
	testDecode();
	testFind();
	testAlias();
	testOperations();
}

UNIT_MAIN(all)
