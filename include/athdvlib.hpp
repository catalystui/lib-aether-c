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

} /* namespace device */
} /* namespace catalyst */
#endif /* ATHDVLIB_HPP */
