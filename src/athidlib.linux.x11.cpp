#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
#include "cmakecfg.h"
#if TARGET_PLATFORM_LINUX
#include "athidlib.internal.linux.hpp"
#include <stdlib.h>

CATALYST_BOOL athid_linux_x11_is_advertised(void) {
    const char* display = getenv("DISPLAY");
    return display != 0 && *display != 0 ? CATALYST_TRUE : CATALYST_FALSE;
}

#endif /* TARGET_PLATFORM_LINUX */
