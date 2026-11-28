#ifndef ATHRSLIB_HPP
#define ATHRSLIB_HPP
#include "catalyst.hpp"
#include "athrslib.h"

namespace catalyst {
namespace resource {

inline RESULT system_get_processor_count(NUINT* count) {
    return ::athrs_system_get_processor_count(count);
}

inline RESULT system_get_page_size(NUINT* size) {
    return ::athrs_system_get_page_size(size);
}

#if CATALYST_SUPPORTS_64BIT
inline RESULT system_get_physical_memory(ULONG* size) {
    return ::athrs_system_get_physical_memory(size);
}
#endif

} /* namespace resource */
} /* namespace catalyst */
#endif
