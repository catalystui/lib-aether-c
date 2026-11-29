#ifndef ATHIDLIB_INTERNAL_LINUX_HPP
#define ATHIDLIB_INTERNAL_LINUX_HPP
#include "catalyst.h"

/* Inspect process environment hints only; callers must not modify the
 * environment concurrently. Neither function verifies server connectivity. */
CATALYST_BOOL athid_linux_x11_is_advertised(void);
CATALYST_BOOL athid_linux_wayland_is_advertised(void);

#endif /* ATHIDLIB_INTERNAL_LINUX_HPP */
