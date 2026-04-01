/* Minimal <windows.h> bridge to the active game platform header. */
#pragma once

#if __has_include("ra_platform.h")
#include "ra_platform.h"
#elif __has_include("td_platform.h")
#include "td_platform.h"
#else
#error "windows.h compat stub requires ra_platform.h or td_platform.h in the include path"
#endif
