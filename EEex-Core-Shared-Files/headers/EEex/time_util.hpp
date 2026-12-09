
#pragma once

#ifdef _WIN32
#include <Windows.h>
#else
#include "infinity_loader_common_api.h"
#endif

//-----------------------------//
//          Type Defs          //
//-----------------------------//

typedef long long TimeType;

//-----------------------------//
//          Functions          //
//-----------------------------//

DWORD getHighestRefreshRate();
TimeType getInitTime();
TimeType getTime();
void initTimeUtil();
