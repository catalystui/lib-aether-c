#include "athdvlib.h"
#include "catalyst.hpp"

CATALYST_RESULT athdv_display_get_edid(CATMMLIB_POINTER, CATALYST_NUINT,
    CATMMLIB_POINTERW, CATALYST_NUINT, CATALYST_NUINT* required) {
    *required = 0;
    return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x01, 0x01, 0);
}
