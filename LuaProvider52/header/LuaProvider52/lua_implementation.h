
#if defined(_WIN64) || defined(__x86_64__)
#include "lua_implementation_x64.h"
#else
#include "lua_implementation_x32.h"
#endif
