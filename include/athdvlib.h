#ifndef ATHDVLIB_H
#define ATHDVLIB_H
#include "catalyst.h"
#include "catmmlib.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Export API */
#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(ATHDVLIB_EXPORTS)
        #define ATHDVLIB_API __declspec(dllexport)
    #elif defined(ATHDVLIB_USE_DLL)
        #define ATHDVLIB_API __declspec(dllimport)
    #else
        #define ATHDVLIB_API
    #endif
#else
    #define ATHDVLIB_API
#endif

/* -------------------------------------------------------------------------------------------------
 * C API :: DISPLAY OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Retrieve the native EDID associated with a display.
 * Display points to the native representation for the current platform:
 * Windows HMONITOR value, Darwin CGDirectDisplayID value, Linux DRM connector
 * path (terminated UTF-8, extent includes the terminator). Display_size is
 * its readable byte extent. Neither the reference nor output is owned by Aether.
 * Pass output = 0 and capacity = 0 to query the required byte count.
 * Otherwise output is writable for capacity bytes; required is writable and
 * does not overlap either buffer. Display and output do not overlap.
 * Insufficient capacity leaves output unchanged and reports required bytes.
 * Other failures leave output unchanged and set required to zero.
 * Return native EDID bytes only; do not synthesize or interpret them.
 */
ATHDVLIB_API CATALYST_RESULT athdv_display_get_edid(
    CATMMLIB_POINTER display,
    CATALYST_NUINT display_size,
    CATMMLIB_POINTERW output,
    CATALYST_NUINT capacity,
    CATALYST_NUINT* required
);

/* -------------------------------------------------------------------------------------------------
 * C API :: EDID OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Retrieve the display descriptor from a readable EDID base block.
 * Edid provides at least 128 readable bytes; output provides 14 writable
 * ASCII code units, including termination, and does not overlap edid.
 * Produces an empty string when no decodable descriptor is present.
 * Extracts the first decodable name; does not validate the entire EDID.
 */
ATHDVLIB_API void athdv_edid_get_descriptor(
    CATMMLIB_POINTER edid,
    CATALYST_ASCIIW output
);

/** Retrieve the manufacturer identifier from a readable EDID base block.
 * Edid provides at least 128 readable bytes; output provides 4 writable
 * ASCII code units, including termination, and does not overlap edid.
 * Produces an empty string when no decodable identifier is present.
 * Extracts the three EISA letters; does not validate the entire EDID.
 */
ATHDVLIB_API void athdv_edid_get_manufacturer(
    CATMMLIB_POINTER edid,
    CATALYST_ASCIIW output
);

#ifdef __cplusplus
} /* extern C */
#endif
#endif /* ATHDVLIB_H */
