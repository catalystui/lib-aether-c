#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
#include "cmakecfg.h"
#if TARGET_PLATFORM_LINUX
#include "athidlib.internal.linux.hpp"
#include "catalyst.hpp"
#include <stdlib.h>

using namespace catalyst;

BOOL athid_linux_wayland_is_advertised(void) {
    const char* wayland = getenv("WAYLAND_DISPLAY");
    const char* socket = getenv("WAYLAND_SOCKET");
    return (wayland != 0 && *wayland != 0) || (socket != 0 && *socket != 0)
        ? TRUE : FALSE;
}

#endif /* TARGET_PLATFORM_LINUX */
