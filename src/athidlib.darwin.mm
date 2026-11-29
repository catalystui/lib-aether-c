#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE 1
#endif
#include "cmakecfg.h"
#if TARGET_PLATFORM_DARWIN
#include "athidlib.internal.hpp"
#include "athidlib.h"
#include "catalyst.hpp"
#include "catmmlib.h"
#include <sys/utsname.h>
#include <errno.h>
#include <sys/sysctl.h>
/* sysctl.h transitively includes Mach Boolean macros. */
#undef TRUE
#undef FALSE


/* -------------------------------------------------------------------------------------------------
 * Native text retrieval
 * ------------------------------------------------------------------------------------------------- */

static catalyst::STATUS_CODE athid_errno_status(int error) {
    switch (error) {
        case EACCES:
        case EPERM: return catalyst::STATUS_CODE_ERROR_ACCESS_DENIED;
        case ENOENT: return catalyst::STATUS_CODE_ERROR_NOT_FOUND;
        case ENOSYS: return catalyst::STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED;
        case EINTR: return catalyst::STATUS_CODE_ERROR_INTERRUPTED;
        case ENOMEM: return catalyst::STATUS_CODE_ERROR_ALLOCATION_FAILED;
        default: return catalyst::STATUS_CODE_ERROR_IO_ERROR;
    }
}

/* -------------------------------------------------------------------------------------------------
 * Darwin distribution identification
 * ------------------------------------------------------------------------------------------------- */

static CATALYST_RESULT athid_distribution_version(ATHIDLIB_FIELD field, catalyst::UTF8W output,
    catalyst::NUINT capacity, catalyst::NUINT* required) {
    catalyst::CONTEXT_CODE context = (catalyst::CONTEXT_CODE) field;
    char local[128];
    char* value = local;
    CATMMLIB_POINTERW storage = 0;
    size_t length = sizeof(local);
    size_t allocated = length;
    if (sysctlbyname("kern.osproductversion", value, &length, 0, 0) != 0) {
        int error = errno;
        if (error != ENOMEM) {
            return catalyst::RESULT(error == ENOENT ? catalyst::STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED
                : athid_errno_status(error), context, 0x14, 0);
        }
        length = 0;
        if (sysctlbyname("kern.osproductversion", 0, &length, 0, 0) != 0) {
            return catalyst::RESULT(errno == ENOENT ? catalyst::STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED
                : athid_errno_status(errno), context, 0x23, 0);
        }
        if (length == 0) return catalyst::RESULT(catalyst::STATUS_CODE_ERROR_NOT_FOUND, context, 0x15, 0);
        if (length > CATALYST_NUINT_MAX) return catalyst::RESULT(catalyst::STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, 0x24, 0);
        allocated = length;
        catalyst::RESULT allocation = catmm_alloc(&storage, (catalyst::NUINT) length);
        if (!catalyst::status_code_is_success(allocation.status)) {
            return catalyst::RESULT(allocation.status, context, 0x16, allocation.detail);
        }
        value = (char*) storage;
        if (sysctlbyname("kern.osproductversion", value, &length, 0, 0) != 0) {
            return athid_release(storage, catalyst::RESULT(athid_errno_status(errno), context, 0x17, 0), 0x25, required);
        }
    }
    catalyst::RESULT result;
    if (length == 0 || length > allocated || value[length - 1] != 0) {
        result = catalyst::RESULT(catalyst::STATUS_CODE_ERROR_MALFORMED_INPUT, context, 0x18, 0);
    } else {
        size_t i = 0;
        while (i < length - 1 && value[i] != 0) ++i;
        if (i != length - 1) result = catalyst::RESULT(catalyst::STATUS_CODE_ERROR_MALFORMED_INPUT, context, 0x26, 0);
        else result = athid_copy(field, value, output, capacity, required);
    }
    return athid_release(storage, result, 0x27, required);
}

/* -------------------------------------------------------------------------------------------------
 * System identification
 * ------------------------------------------------------------------------------------------------- */

CATALYST_RESULT athid_platform_get(ATHIDLIB_FIELD field, catalyst::UTF8W output,
    catalyst::NUINT capacity, catalyst::NUINT* required) {
    catalyst::CONTEXT_CODE context = (catalyst::CONTEXT_CODE) field;
    if (field == ATHIDLIB_FIELD_DISTRIBUTION) return athid_copy(field, "macOS", output, capacity, required);
    if (field == ATHIDLIB_FIELD_DISTRIBUTION_VERSION) {
        return athid_distribution_version(field, output, capacity, required);
    }
    struct utsname system;
    if (uname(&system) != 0) return catalyst::RESULT(athid_errno_status(errno), context, 0x19, 0);
    switch (field) {
        case ATHIDLIB_FIELD_NAME: return athid_copy(field, system.sysname, output, capacity, required);
        case ATHIDLIB_FIELD_VERSION: return athid_copy(field, system.release, output, capacity, required);
        case ATHIDLIB_FIELD_HOSTNAME: return athid_copy(field, system.nodename, output, capacity, required);
        default: return catalyst::RESULT(catalyst::STATUS_CODE_FATAL_INVARIANT_VIOLATION, context, 0x1A, 0);
    }
}

ATHIDLIB_SYSTEM athid_system_get_type(void) {
    return ATHIDLIB_SYSTEM_DARWIN;
}

ATHIDLIB_DISPLAY_SERVER athid_system_get_display_server(void) {
    return ATHIDLIB_DISPLAY_SERVER_QUARTZ;
}

ATHIDLIB_ARCHITECTURE athid_system_get_architecture(void) {
    /* hw.optional.arm64 describes the host even under Rosetta. */
    int arm64 = 0;
    size_t size = sizeof(arm64);
    if (sysctlbyname("hw.optional.arm64", &arm64, &size, 0, 0) == 0) {
        if (size != sizeof(arm64) || (arm64 != 0 && arm64 != 1))
            return ATHIDLIB_ARCHITECTURE_UNKNOWN;
        if (arm64) return ATHIDLIB_ARCHITECTURE_ARM64;
    } else if (errno != ENOENT) return ATHIDLIB_ARCHITECTURE_UNKNOWN;
    struct utsname system;
    if (uname(&system) != 0 || !system.machine[0]) return ATHIDLIB_ARCHITECTURE_UNKNOWN;
    return athid_architecture_from_name(system.machine);
}

#endif /* TARGET_PLATFORM_DARWIN */
