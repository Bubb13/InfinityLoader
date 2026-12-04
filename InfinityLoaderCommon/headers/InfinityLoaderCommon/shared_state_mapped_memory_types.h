
#pragma once

#include "opaque_object.h"

#ifdef _WIN32
#include <Windows.h>
#endif

class SharedIO {
private:
	friend class SharedStateMappedMemory;
	DWORD parentProcessId;
	HANDLE hStdIn;
	HANDLE hStdOut;
	HANDLE hStdErr;
};

class SharedOptions {
private:
	friend class SharedStateMappedMemory;
	bool debug;
	bool pause;
	bool protonCompatibility;
	bool targetSpawnsConsole;
};

class SharedStateMappedMemoryData {
private:
	friend class SharedStateMappedMemory;
	SharedIO io;
	SharedOptions options;
};

class SharedStateMappedMemory : OpaqueObject::Obj<SharedStateMappedMemoryData> {
public:
	OpaqueObjectBoilerplateDef(SharedStateMappedMemory)
	// Static Functions
	static DWORD Create(HANDLE& mappedMemoryHandleOut, SharedStateMappedMemory& mappedMemoryOut);
	static DWORD CreateFromHandle(HANDLE mappedMemoryHandle, SharedStateMappedMemory& mappedMemoryOut);
	// Non-Static Functions
	EXPORT DWORD& ParentProcessId();
	EXPORT HANDLE& StdIn();
	EXPORT HANDLE& StdOut();
	EXPORT HANDLE& StdErr();
	EXPORT bool& Debug();
	EXPORT bool& Pause();
	EXPORT bool& ProtonCompatibility();
	EXPORT bool& TargetSpawnsConsole();
};
