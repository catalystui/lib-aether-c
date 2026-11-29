#include "athidlib.h"
#include "athidlib.internal.hpp"
#include "catalyst.hpp"

/* No system identification backend is available for this target. */
ATHIDLIB_SYSTEM athid_system_get_type(void) {
    return ATHIDLIB_SYSTEM_UNKNOWN;
}

ATHIDLIB_ARCHITECTURE athid_system_get_architecture(void) {
    return ATHIDLIB_ARCHITECTURE_UNKNOWN;
}

ATHIDLIB_DISPLAY_SERVER athid_system_get_display_server(void) {
    return ATHIDLIB_DISPLAY_SERVER_UNKNOWN;
}

CATALYST_RESULT athid_platform_get(ATHIDLIB_FIELD field, CATALYST_UTF8W,
    CATALYST_NUINT, CATALYST_NUINT*) {
    return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_NOT_IMPLEMENTED,
        (CATALYST_CONTEXT_CODE) field, 0x70, 0);
}
