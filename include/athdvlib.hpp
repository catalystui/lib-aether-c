#ifndef ATHDVLIB_HPP
#define ATHDVLIB_HPP
#include "catalyst.hpp"
#include "catmmlib.hpp"
#include "athdvlib.h"

namespace catalyst {
namespace device {

inline RESULT display_get_edid(POINTER display, NUINT display_size, POINTERW output, NUINT capacity, NUINT* required) {
    return ::athdv_display_get_edid(display, display_size, output, capacity, required);
}

inline void edid_get_descriptor(POINTER edid, ASCIIW output) {
    ::athdv_edid_get_descriptor(edid, output);
}

inline void edid_get_manufacturer(POINTER edid, ASCIIW output) {
    ::athdv_edid_get_manufacturer(edid, output);
}

} /* namespace device */
} /* namespace catalyst */
#endif /* ATHDVLIB_HPP */
