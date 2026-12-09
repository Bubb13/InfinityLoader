
#pragma once

#ifdef _WIN32
#include <Windows.h>
#endif

///////////////
// Functions //
///////////////

#ifdef _WIN32
HMODULE findLoadedModule(const TCHAR *const lookingForName);
bool findSectionInfo(HMODULE module, const char* sectionName, void*& sectionPointer, DWORD& sectionSize);
#endif
void setSegmentProtection(const char* const segmentName, const DWORD protectionFlags);

void disableCodeProtection();
void enableCodeProtection();
