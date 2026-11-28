#ifndef ATHRSLIB_H
#define ATHRSLIB_H
#include "catalyst.h"
#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(ATHRSLIB_EXPORTS)
        #define ATHRSLIB_API __declspec(dllexport)
    #elif defined(ATHRSLIB_USE_DLL)
        #define ATHRSLIB_API __declspec(dllimport)
    #else
        #define ATHRSLIB_API
    #endif
#else
    #define ATHRSLIB_API
#endif

/* All output slots must be writable; zero on failure. */

/** Retrieve the number of online logical processors reported by the system. */
ATHRSLIB_API CATALYST_RESULT athrs_system_get_processor_count(CATALYST_NUINT* count);

/** Retrieve the native base memory page size in bytes. */
ATHRSLIB_API CATALYST_RESULT athrs_system_get_page_size(CATALYST_NUINT* size);

#if CATALYST_SUPPORTS_64BIT
/** Retrieve total physical memory reported by the system, in bytes. */
ATHRSLIB_API CATALYST_RESULT athrs_system_get_physical_memory(CATALYST_ULONG* size);
#endif

#ifdef __cplusplus
}
#endif
#endif
