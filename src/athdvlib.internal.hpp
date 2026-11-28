#ifndef ATHDVLIB_INTERNAL_HPP
#define ATHDVLIB_INTERNAL_HPP
#include "athdvlib.h"
#include "catalyst.hpp"

static CATALYST_RESULT athdv_copy_edid(const void* bytes, CATALYST_NUINT length,
    CATMMLIB_POINTERW output, CATALYST_NUINT capacity, CATALYST_NUINT* required) {
    if (!length) return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_NOT_FOUND, 0x01, 0x01, 0);
    *required = length;
    if (!output) return catalyst::RESULT(CATALYST_STATUS_CODE_SUCCESS, 0x01, 0x02, 0);
    if (capacity < length) return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x01, 0x03, 0);
    catmm_copy(output, bytes, length);
    return catalyst::RESULT(CATALYST_STATUS_CODE_SUCCESS, 0x01, 0x04, 0);
}

#endif
