// The exact Win64 (and, on Linux, SysV) bytes AssemblyWriter emits for what writeCallHookProcAfterCall builds.
#include "infinity_loader_common_api.h"
#include "unit.h"

#include <cstdint>
#include <vector>

using Bytes = std::vector<unsigned char>;

static Bytes emitted(AssemblyWriter& w) {
	return Bytes(w.GetBuffer(), w.GetBuffer() + w.GetSize());
}

static Bytes le32(uint32_t v) { return { (unsigned char)v, (unsigned char)(v >> 8), (unsigned char)(v >> 16), (unsigned char)(v >> 24) }; }
static Bytes cat(std::initializer_list<Bytes> parts) {
	Bytes out;
	for (auto& p : parts) out.insert(out.end(), p.begin(), p.end());
	return out;
}

static void all() {
	const uintptr_t at = 0x140001000;
	AssemblyWriter w = AssemblyWriter::Create();

	w.SetLocation(at);
	w.CallToAddress(at + 0x100); // rel32 from the end of the 5-byte call
	CHECK("call_near", emitted(w) == cat({ { 0xE8 }, le32(0x100 - 5) }) && w.GetCurrentLocation() == at + 5);

	w.SetLocation(at);
	w.JmpToAddress(at - 0x10);
	CHECK("jmp_near_backwards", emitted(w) == cat({ { 0xE9 }, le32((uint32_t)(-0x10 - 5)) }));

	// jmp +8 over the 8-byte target, then call/jmp [rip-14] back at it.
	const Bytes target = { 0x88, 0x77, 0x66, 0x55, 0x44, 0x33, 0x22, 0x11 };
	w.SetLocation(at);
	w.CallToAddressFar(0x1122334455667788);
	CHECK("call_far", emitted(w) == cat({ { 0xEB, 0x08 }, target, { 0xFF, 0x15 }, le32((uint32_t)-14) }));
	w.SetLocation(at);
	w.JmpToAddressFar(0x1122334455667788);
	CHECK("jmp_far", emitted(w) == cat({ { 0xEB, 0x08 }, target, { 0xFF, 0x25 }, le32((uint32_t)-14) }));

#ifdef _WIN32
	const Bytes push = { 0x50, 0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x41, 0x52, 0x41, 0x53 };
	const Bytes pop = { 0x41, 0x5B, 0x41, 0x5A, 0x41, 0x59, 0x41, 0x58, 0x5A, 0x59, 0x58 };
#else
	// + push rsi, push rdi
	const Bytes push = { 0x50, 0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x41, 0x52, 0x41, 0x53, 0x56, 0x57 };
	const Bytes pop = { 0x5F, 0x5E, 0x41, 0x5B, 0x41, 0x5A, 0x41, 0x59, 0x41, 0x58, 0x5A, 0x59, 0x58 };
#endif
	w.SetLocation(at);
	w.PushVolatileRegisters();
	CHECK("push_volatile", emitted(w) == push);
	w.SetLocation(at);
	w.PopVolatileRegisters();
	CHECK("pop_volatile", emitted(w) == pop);

	w.SetLocation(at);
	w.AlignStackAndMakeShadowSpace();
	w.UndoAlignAndShadowSpace();
	CHECK("align_and_undo", (emitted(w) == Bytes{ 0x54, 0x48, 0x83, 0xE4, 0xF0, 0x48, 0x83, 0xEC, 0x20,
		0x48, 0x83, 0xC4, 0x20, 0x5C }));

#ifdef _WIN32
	// rcx, rdx, r8, r9
	const Bytes mov32[] = { { 0x48, 0xC7, 0xC1 }, { 0x48, 0xC7, 0xC2 }, { 0x49, 0xC7, 0xC0 }, { 0x49, 0xC7, 0xC1 } };
	const Bytes mov64[] = { { 0x48, 0xB9 }, { 0x48, 0xBA }, { 0x49, 0xB8 }, { 0x49, 0xB9 } };
#else
	// rdi, rsi, rdx, rcx
	const Bytes mov32[] = { { 0x48, 0xC7, 0xC7 }, { 0x48, 0xC7, 0xC6 }, { 0x48, 0xC7, 0xC2 }, { 0x48, 0xC7, 0xC1 } };
	const Bytes mov64[] = { { 0x48, 0xBF }, { 0x48, 0xBE }, { 0x48, 0xBA }, { 0x48, 0xB9 } };
#endif
	for (size_t i = 0; i < 4; ++i) {
		w.SetLocation(at);
		w.WriteArgImmediate32(i, -2);
		CHECK("arg_imm32", emitted(w) == cat({ mov32[i], le32((uint32_t)-2) }));
		w.SetLocation(at);
		w.WriteArgImmediate64(i, 0x1122334455667788);
		CHECK("arg_imm64", emitted(w) == cat({ mov64[i], target }));
	}

	// Flush copies the buffer to the location and continues from there.
	unsigned char out[16] = {};
	w.SetLocation((uintptr_t)out);
	w.WriteBytesToBuffer(2, 0x90, 0xC3);
	w.Flush();
	CHECK("flush", out[0] == 0x90 && out[1] == 0xC3 && w.GetSize() == 0 && w.GetStartingLocation() == (uintptr_t)out + 2);
}

UNIT_MAIN(all)
