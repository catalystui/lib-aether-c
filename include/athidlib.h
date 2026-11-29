#ifndef ATHIDLIB_H
#define ATHIDLIB_H
#include "catalyst.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Export API */
#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(ATHIDLIB_EXPORTS)
        #define ATHIDLIB_API __declspec(dllexport)
    #elif defined(ATHIDLIB_USE_DLL)
        #define ATHIDLIB_API __declspec(dllimport)
    #else
        #define ATHIDLIB_API
    #endif
#else
    #define ATHIDLIB_API
#endif

/* -------------------------------------------------------------------------------------------------
 * C API :: SYSTEM IDENTIFICATION
 * ------------------------------------------------------------------------------------------------- */

/** An operating system family. UNKNOWN means identification failed; UNSUPPORTED means a known family outside Aether's supported set. */
typedef CATALYST_BYTE ATHIDLIB_SYSTEM;

#define ATHIDLIB_SYSTEM_UNKNOWN     0x00
#define ATHIDLIB_SYSTEM_WINDOWS     0x01
#define ATHIDLIB_SYSTEM_DARWIN      0x02
#define ATHIDLIB_SYSTEM_LINUX       0x03
#define ATHIDLIB_SYSTEM_UNSUPPORTED 0xFF

/** A native system architecture. UNKNOWN means identification failed; UNSUPPORTED means a known architecture outside Aether's supported set. */
typedef CATALYST_BYTE ATHIDLIB_ARCHITECTURE;

#define ATHIDLIB_ARCHITECTURE_UNKNOWN     0x00
#define ATHIDLIB_ARCHITECTURE_X86         0x01
#define ATHIDLIB_ARCHITECTURE_X64         0x02
#define ATHIDLIB_ARCHITECTURE_ARM         0x03
#define ATHIDLIB_ARCHITECTURE_ARM64       0x04
#define ATHIDLIB_ARCHITECTURE_UNSUPPORTED 0xFF

/** A system display server identifier. UNKNOWN means identification failed; HEADLESS means no display environment was identified on a supported target; UNSUPPORTED means an identified server outside the supported set. */
typedef CATALYST_BYTE ATHIDLIB_DISPLAY_SERVER;

#define ATHIDLIB_DISPLAY_SERVER_UNKNOWN    0x00
#define ATHIDLIB_DISPLAY_SERVER_HEADLESS   0x01
#define ATHIDLIB_DISPLAY_SERVER_WIN16      0x02
#define ATHIDLIB_DISPLAY_SERVER_WIN32      0x03
#define ATHIDLIB_DISPLAY_SERVER_TOOLBOX    0x04
#define ATHIDLIB_DISPLAY_SERVER_QUARTZ     0x05
#define ATHIDLIB_DISPLAY_SERVER_X11        0x06
#define ATHIDLIB_DISPLAY_SERVER_WAYLAND    0x07
#define ATHIDLIB_DISPLAY_SERVER_UNSUPPORTED 0xFF

/** Retrieve the operating system family. */
ATHIDLIB_API ATHIDLIB_SYSTEM athid_system_get_type(void);

/** Retrieve the native system architecture, not the executing application's architecture. */
ATHIDLIB_API ATHIDLIB_ARCHITECTURE athid_system_get_architecture(void);

/** Retrieve the system display server from native platform or session information; does not verify connectivity. */
ATHIDLIB_API ATHIDLIB_DISPLAY_SERVER athid_system_get_display_server(void);

/* Text queries use caller-owned UTF-8 storage; capacity and required include
 * the terminating zero. Pass output = 0 and capacity = 0 to query the size.
 * Otherwise output must be writable for capacity units; required must be
 * writable and must not overlap output. Insufficient
 * capacity leaves output unchanged. Other failures set required to zero. */

/** Retrieve the operating system name. */
ATHIDLIB_API CATALYST_RESULT athid_system_get_name(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);

/** Retrieve the operating system version. */
ATHIDLIB_API CATALYST_RESULT athid_system_get_version(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);

/** Retrieve the operating system distribution name. */
ATHIDLIB_API CATALYST_RESULT athid_system_get_distribution(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);

/** Retrieve the operating system distribution version. */
ATHIDLIB_API CATALYST_RESULT athid_system_get_distribution_version(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);

/** Retrieve the system hostname. */
ATHIDLIB_API CATALYST_RESULT athid_system_get_hostname(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);

#ifdef __cplusplus
} /* extern C */
#endif
#endif /* ATHIDLIB_H */
