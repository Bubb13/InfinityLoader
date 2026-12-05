
#include "time_util.hpp"

#ifndef _WIN32
#include <time.h>
#endif

//---------------------------//
//          Globals          //
//---------------------------//

#ifdef _WIN32
TimeType numTicksInMicrosecond;
#endif
TimeType initTime;

//-----------------------------//
//          Functions          //
//-----------------------------//

#ifdef _WIN32
DWORD getHighestRefreshRate()
{
	DWORD highestRefreshRate = 0;

	DISPLAY_DEVICE displayDevice;
	displayDevice.cb = sizeof(DISPLAY_DEVICE);

	DEVMODE devMode;
	devMode.dmSize = sizeof(DEVMODE);
	devMode.dmDriverExtra = 0;

	for (DWORD deviceIndex = 0; EnumDisplayDevices(NULL, deviceIndex, &displayDevice, 0); ++deviceIndex)
	{
		if ((displayDevice.StateFlags & DISPLAY_DEVICE_ACTIVE) == 0)
		{
			continue;
		}

		if (!EnumDisplaySettings(displayDevice.DeviceName, ENUM_CURRENT_SETTINGS, &devMode))
		{
			continue;
		}

		if (devMode.dmDisplayFrequency > highestRefreshRate)
		{
			highestRefreshRate = devMode.dmDisplayFrequency;
		}
	}

	return highestRefreshRate;
}
#else
DWORD getHighestRefreshRate()
{
	struct DisplayMode { unsigned int format; int w; int h; int refresh_rate; void* driverdata; }; // SDL_DisplayMode

	// The game links SDL statically: reach it through the executable's symbol table.
	uintptr_t getNumVideoDisplays, getCurrentDisplayMode;
	if (FindExeSymbol("SDL_GetNumVideoDisplays", getNumVideoDisplays) != ERROR_SUCCESS
		|| FindExeSymbol("SDL_GetCurrentDisplayMode", getCurrentDisplayMode) != ERROR_SUCCESS)
	{
		return 0;
	}

	DWORD highestRefreshRate = 0;
	for (int i = reinterpret_cast<int(*)()>(getNumVideoDisplays)(); i-- > 0;)
	{
		DisplayMode mode;
		if (reinterpret_cast<int(*)(int, DisplayMode*)>(getCurrentDisplayMode)(i, &mode) == 0 && mode.refresh_rate > 0
			&& static_cast<DWORD>(mode.refresh_rate) > highestRefreshRate)
		{
			highestRefreshRate = mode.refresh_rate;
		}
	}
	return highestRefreshRate;
}
#endif

TimeType getInitTime()
{
	return initTime;
}

#ifdef _WIN32
TimeType getTime()
{
	LARGE_INTEGER result;
	QueryPerformanceCounter(&result);
	return result.QuadPart / numTicksInMicrosecond;
}

void initTimeUtil()
{
	LARGE_INTEGER result;
	QueryPerformanceFrequency(&result);
	numTicksInMicrosecond = result.QuadPart / 1000000;
	initTime = getTime();
}
#else
TimeType getTime()
{
	timespec now;
	clock_gettime(CLOCK_MONOTONIC, &now);
	return now.tv_sec * 1000000LL + now.tv_nsec / 1000;
}

void initTimeUtil()
{
	initTime = getTime();
}
#endif
