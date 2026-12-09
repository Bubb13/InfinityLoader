
#pragma once

#include "opaque_object_api.h"

#ifdef _WIN32
#include <Windows.h>
#endif

class SharedStateMappedMemory {
private:
	void* imp;
public:
	OpaqueObjectBoilerplateAPIDef(SharedStateMappedMemory)
	// Non-Static Functions
	IMPORT DWORD& ParentProcessId();
	IMPORT HANDLE& StdIn();
	IMPORT HANDLE& StdOut();
	IMPORT HANDLE& StdErr();
	IMPORT bool& Debug();
	IMPORT bool& Pause();
	IMPORT bool& ProtonCompatibility();
	IMPORT bool& TargetSpawnsConsole();
};
