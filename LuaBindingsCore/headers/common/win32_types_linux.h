#pragma once
// Linux only: the Win32 types the generated v2.7.3.0 headers name (windows.h provides them on Windows; they are in
// ignore_header_types.txt). Layouts are the IDA header's; the Linux engine is the same source.

#include <cstdio>
#include <cstring>

typedef int BOOL;
typedef int INT;
typedef int HRESULT;
typedef long LRESULT;
typedef FILE _iobuf;

inline int _mbscmp(const unsigned char* a, const unsigned char* b) { return strcmp(reinterpret_cast<const char*>(a), reinterpret_cast<const char*>(b)); } // shortcut: bytewise, not MBCS-aware; the engine's labels are ASCII

struct HDC__ { int unused; }; // as windows.h declares the handle types
struct HGLRC__ { int unused; };
struct HMONITOR__ { int unused; };
struct HWND__ { int unused; };

struct tagPOINT { int x; int y; };
struct tagSIZE { int cx; int cy; };
struct tagRECT { int left; int top; int right; int bottom; };
struct tagRGBQUAD { unsigned char rgbBlue; unsigned char rgbGreen; unsigned char rgbRed; unsigned char rgbReserved; };
struct tagPALETTEENTRY { unsigned char peRed; unsigned char peGreen; unsigned char peBlue; unsigned char peFlags; };
struct _GUID { unsigned int Data1; unsigned short Data2; unsigned short Data3; unsigned char Data4[8]; };

struct tagBITMAPINFOHEADER {
	unsigned int biSize;
	int biWidth;
	int biHeight;
	unsigned short biPlanes;
	unsigned short biBitCount;
	unsigned int biCompression;
	unsigned int biSizeImage;
	int biXPelsPerMeter;
	int biYPelsPerMeter;
	unsigned int biClrUsed;
	unsigned int biClrImportant;
};

#pragma pack(push, 2)
struct tagBITMAPFILEHEADER {
	unsigned short bfType;
	unsigned int bfSize;
	unsigned short bfReserved1;
	unsigned short bfReserved2;
	unsigned int bfOffBits;
};
#pragma pack(pop)

static_assert(sizeof(tagBITMAPFILEHEADER) == 14 && sizeof(tagBITMAPINFOHEADER) == 40 && sizeof(_GUID) == 16);
