
#pragma once

#ifdef _WIN32
#include <Windows.h>
#endif

#include "dll_api.h"

//////////
// Main //
//////////

IMPORT DWORD InitUtil(SharedState argSharedState);

////////////////////////
// Exception Handling //
////////////////////////

#ifdef _WIN32
IMPORT void DumpCrashInfo(EXCEPTION_POINTERS* pointers);
#else
IMPORT void DumpCrashInfo(int signal);
#endif
