
#include "assembly_writer.h"
#include "infinity_loader_common.h"
#include "opaque_object.h"

////////////////////////
// AssemblyWriterData //
////////////////////////

AssemblyWriterData::AssemblyWriterData() :
	bufferSize(1024),
	buffer(new unsigned char[bufferSize]),
	curI(0),
	startMemAddress(0),
	curMemAddress(0)
{}

////////////////////
// AssemblyWriter //
////////////////////

OpaqueObjectBoilerplateImp(AssemblyWriter, AssemblyWriterData)

EXPORT AssemblyWriter AssemblyWriter::Create() {
	return AssemblyWriter{ OpaqueObject::AllocMode::NOW };
}

EXPORT const unsigned char* AssemblyWriter::GetBuffer() {
	return data()->buffer;
}

EXPORT uintptr_t AssemblyWriter::GetCurrentLocation() {
	return data()->curMemAddress;
}

EXPORT uintptr_t AssemblyWriter::GetStartingLocation() {
	return data()->startMemAddress;
}

EXPORT size_t AssemblyWriter::GetSize() {
	return data()->curI;
}

EXPORT void AssemblyWriter::AlignStackAndMakeShadowSpace() {
#if defined(_WIN64) || defined(__x86_64__)
	// push rsp
	// and rsp, 0xFFFFFFFFFFFFFFF0
	// sub rsp, 0x20
	WriteBytesToBuffer(9, 0x54, 0x48, 0x83, 0xE4, 0xF0, 0x48, 0x83, 0xEC, 0x20);
#endif
}

void AssemblyWriter::branchUsingIndirect64(uintptr_t destAddress, unsigned char branchOpcode) {

	WriteBytesToBuffer(2, 0xEB, 0x8); // JMP
	WriteNumberToBuffer(destAddress, 8); // (QWORD)

	WriteBytesToBuffer(2, 0xFF, branchOpcode); // CALL/JMP [&QWORD]
	WriteRelativeToBuffer32(data()->curMemAddress - 10);
}

EXPORT void AssemblyWriter::CallToAddress(uintptr_t address) {
	WriteBytesToBuffer(1, 0xE8);
	WriteRelativeToBuffer32(address);
}

EXPORT void AssemblyWriter::CallToAddressFar(uintptr_t address) {
#if defined(_WIN64) || defined(__x86_64__)
	branchUsingIndirect64(address, 0x15);
#else
	WriteBytesToBuffer(1, 0xE8);
	WriteRelativeToBuffer32(address);
#endif
}

EXPORT void AssemblyWriter::Flush() {
	AssemblyWriterData *const data = this->data();
	memcpy_s(reinterpret_cast<void*>(data->startMemAddress), data->curI, data->buffer, data->curI);
	data->startMemAddress = data->curMemAddress;
	data->curI = 0;
}

EXPORT void AssemblyWriter::JmpToAddress(uintptr_t address) {
	WriteBytesToBuffer(1, 0xE9);
	WriteRelativeToBuffer32(address);
}

EXPORT void AssemblyWriter::JmpToAddressFar(uintptr_t address) {
#if defined(_WIN64) || defined(__x86_64__)
	branchUsingIndirect64(address, 0x25);
#else
	WriteBytesToBuffer(1, 0xE9);
	WriteRelativeToBuffer32(address);
#endif
}

EXPORT void AssemblyWriter::PopVolatileRegisters() {
#if defined(_WIN64)
	WriteBytesToBuffer(11, 0x41, 0x5B, 0x41, 0x5A, 0x41, 0x59, 0x41, 0x58, 0x5A, 0x59, 0x58);
#elif defined(__x86_64__)
	// SysV: rdi and rsi are volatile too
	WriteBytesToBuffer(13, 0x5F, 0x5E, 0x41, 0x5B, 0x41, 0x5A, 0x41, 0x59, 0x41, 0x58, 0x5A, 0x59, 0x58);
#else
	WriteBytesToBuffer(3, 0x59, 0x5A, 0x58);
#endif
}

EXPORT void AssemblyWriter::PrintBuffer() {
	AssemblyWriterData *const data = this->data();
	FPrint("[?][InfinityLoaderCommon.dll] AssemblyWriter::PrintBuffer() - Debug dump of AssemblyWriter located at %p: ", reinterpret_cast<void*>(data->startMemAddress));
	for (size_t i = 0; i < data->curI; ++i) {
		FPrint("%02X ", data->buffer[i]);
	}
	Print("\n");
}

EXPORT void AssemblyWriter::PushVolatileRegisters() {
#if defined(_WIN64)
	WriteBytesToBuffer(11, 0x50, 0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x41, 0x52, 0x41, 0x53);
#elif defined(__x86_64__)
	WriteBytesToBuffer(13, 0x50, 0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x41, 0x52, 0x41, 0x53, 0x56, 0x57);
#else
	WriteBytesToBuffer(3, 0x50, 0x52, 0x51);
#endif
}

EXPORT void AssemblyWriter::SetLocation(uintptr_t newCurMemAddress) {
	AssemblyWriterData *const data = this->data();
	data->curI = 0;
	data->startMemAddress = newCurMemAddress;
	data->curMemAddress = newCurMemAddress;
}

EXPORT void AssemblyWriter::UndoAlignAndShadowSpace() {
#if defined(_WIN64) || defined(__x86_64__)
	WriteBytesToBuffer(5, 0x48, 0x83, 0xC4, 0x20, 0x5C);
#endif
}

EXPORT void AssemblyWriter::WriteArgImmediate32(size_t argI, __int32 num) {

#if defined(_WIN64)
	switch (argI) {
		case 0: WriteBytesToBuffer(3, 0x48, 0xC7, 0xC1); break;
		case 1: WriteBytesToBuffer(3, 0x48, 0xC7, 0xC2); break;
		case 2: WriteBytesToBuffer(3, 0x49, 0xC7, 0xC0); break;
		case 3: WriteBytesToBuffer(3, 0x49, 0xC7, 0xC1); break;
		default: MessageBoxFormat(TEXT("InfinityLoaderCommon.dll"), MB_ICONERROR, TEXT("[!] AssemblyWriter::WriteArgImmediate32() - Internal error; unhandled argI: %d"), argI); return;
	}
#elif defined(__x86_64__)
	switch (argI) { // SysV: rdi, rsi, rdx, rcx
		case 0: WriteBytesToBuffer(3, 0x48, 0xC7, 0xC7); break;
		case 1: WriteBytesToBuffer(3, 0x48, 0xC7, 0xC6); break;
		case 2: WriteBytesToBuffer(3, 0x48, 0xC7, 0xC2); break;
		case 3: WriteBytesToBuffer(3, 0x48, 0xC7, 0xC1); break;
		default: MessageBoxFormat(TEXT("InfinityLoaderCommon.dll"), MB_ICONERROR, TEXT("[!] AssemblyWriter::WriteArgImmediate32() - Internal error; unhandled argI: %d"), argI); return;
	}
#else
	WriteBytesToBuffer(1, 0x68);
#endif

	WriteNumberToBuffer(num, 4);
}

EXPORT void AssemblyWriter::WriteArgImmediate64(size_t argI, __int64 num) {

#if defined(_WIN64)
	switch (argI) {
		case 0: WriteBytesToBuffer(2, 0x48, 0xB9); break;
		case 1: WriteBytesToBuffer(2, 0x48, 0xBA); break;
		case 2: WriteBytesToBuffer(2, 0x49, 0xB8); break;
		case 3: WriteBytesToBuffer(2, 0x49, 0xB9); break;
		default: MessageBoxFormat(TEXT("InfinityLoaderCommon.dll"), MB_ICONERROR, TEXT("[!] AssemblyWriter::WriteArgImmediate64() - Internal error; unhandled argI: %d"), argI); return;
	}
#elif defined(__x86_64__)
	switch (argI) { // SysV: rdi, rsi, rdx, rcx
		case 0: WriteBytesToBuffer(2, 0x48, 0xBF); break;
		case 1: WriteBytesToBuffer(2, 0x48, 0xBE); break;
		case 2: WriteBytesToBuffer(2, 0x48, 0xBA); break;
		case 3: WriteBytesToBuffer(2, 0x48, 0xB9); break;
		default: MessageBoxFormat(TEXT("InfinityLoaderCommon.dll"), MB_ICONERROR, TEXT("[!] AssemblyWriter::WriteArgImmediate64() - Internal error; unhandled argI: %d"), argI); return;
	}
#else
	#error "AssemblyWriter::WriteArgImmediate64() is x64 only"
#endif

	WriteNumberToBuffer(num, 8);
}

EXPORT void AssemblyWriter::WriteArgImmediatePtr(size_t argI, uintptr_t num) {
#if defined(_WIN64) || defined(__x86_64__)
	WriteArgImmediate64(argI, num);
#else
	WriteArgImmediate32(argI, num);
#endif
}

EXPORT void AssemblyWriter::WriteBytesToBuffer(size_t numBytes, ...) {
	AssemblyWriterData *const data = this->data();
	va_list args;
	va_start(args, numBytes);
	for (size_t i = 0; i < numBytes; ++i) {
		unsigned char byte = static_cast<unsigned char>(va_arg(args, int)); // varargs promote to int
		data->buffer[data->curI++] = byte;
		++data->curMemAddress;
	}
	va_end(args);
}

EXPORT void AssemblyWriter::WriteNumberToBuffer(uintptr_t pointer, size_t writeSize) {
	AssemblyWriterData *const data = this->data();
	for (size_t i = 0; i < writeSize; ++i) {
		data->buffer[data->curI++] = pointer & 0xFF;
		++data->curMemAddress;
		pointer = pointer >> 8;
	}
}

EXPORT void AssemblyWriter::WriteRelativeToBuffer32(uintptr_t relAddress) {
	uintptr_t destOffset = relAddress - (data()->curMemAddress + 4);
	WriteNumberToBuffer(destOffset, 4);
}
