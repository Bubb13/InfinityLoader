
#pragma once

#include "infinity_loader_common_api.h"

/////////////
// Globals //
/////////////

extern bool attemptUseCached;

// Pattern cache keys. Linux caches image-relative offsets (PIE), under its own names: on a case-insensitive
// partition the Windows and Linux INI/db are one file.
#ifdef _WIN32
#define CACHED_EXE_TIME_KEY TEXT("CachedExeTime")
#define CACHED_ADDRESS_KEY TEXT("CachedAddress")
#define CACHED_ADDRESSES_KEY TEXT("CachedAddresses")
#else
#define CACHED_EXE_TIME_KEY TEXT("CachedLinuxExeTime")
#define CACHED_ADDRESS_KEY TEXT("CachedOffset")
#define CACHED_ADDRESSES_KEY TEXT("CachedOffsets")
#endif

///////////////
// Functions //
///////////////

DWORD loadExeNameForPatterns();

DWORD findINICategoryPattern(void* sectionPtr, DWORD sectionSize, const String& iniPath,
	const String& originalINICategoryName, PatternValueHandle& valueHandleOut);

////////////////////////
// Template Functions //
////////////////////////

template<typename AddressType>
bool setSinglePatternValue(const String& name, AddressType address, PatternValueHandle& patternHandleOut)
{
	if (sharedState().GetOrCreatePatternValue(name, PatternValueType::SINGLE, patternHandleOut))
	{
		FPrintT(TEXT("[!][InfinityLoaderDLL.dll] setSinglePatternValue() - [%s].Type must be SINGLE\n"), name.c_str());
		return false;
	}

	sharedState().SetSinglePatternValue(patternHandleOut, (uintptr_t)address);
	return true;
}

template<typename AddressType>
bool setSinglePatternValue(const String& name, AddressType address)
{
	PatternValueHandle patternHandle;
	return setSinglePatternValue(name, address, patternHandle);
}
