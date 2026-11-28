#include "athrslib.h"
#include "catalyst.hpp"
#include "cmakecfg.h"
#include <unistd.h>
#include <errno.h>
#if TARGET_PLATFORM_DARWIN
#include <sys/types.h>
#include <sys/sysctl.h>
#elif TARGET_PLATFORM_LINUX
#include <sys/sysinfo.h>
#endif
#undef TRUE
#undef FALSE

static catalyst::STATUS_CODE athrs_native_error(int error) {
    switch (error) {
        case EACCES: case EPERM: return CATALYST_STATUS_CODE_ERROR_ACCESS_DENIED;
        case ENOSYS: case EINVAL: return CATALYST_STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED;
        case EINTR: return CATALYST_STATUS_CODE_ERROR_INTERRUPTED;
        case ENOMEM: return CATALYST_STATUS_CODE_ERROR_ALLOCATION_FAILED;
        default: return CATALYST_STATUS_CODE_ERROR_IO_ERROR;
    }
}

static CATALYST_RESULT athrs_sysconf(int name, catalyst::CONTEXT_CODE context, CATALYST_NUINT* output) {
    *output = 0;
    errno = 0;
    long value = sysconf(name);
    if (value == -1) return catalyst::RESULT(errno ? athrs_native_error(errno) : CATALYST_STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, context, 0x01, 0);
    if (value <= 0) return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT, context, 0x02, 0);
    if ((unsigned long) value > CATALYST_NUINT_MAX) return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, 0x03, 0);
    *output = (CATALYST_NUINT) value;
    return catalyst::RESULT(CATALYST_STATUS_CODE_SUCCESS, context, 0x04, 0);
}

CATALYST_RESULT athrs_system_get_processor_count(CATALYST_NUINT* count) {
    return athrs_sysconf(_SC_NPROCESSORS_ONLN, 0x01, count);
}

CATALYST_RESULT athrs_system_get_page_size(CATALYST_NUINT* size) {
    return athrs_sysconf(_SC_PAGESIZE, 0x02, size);
}

#if CATALYST_SUPPORTS_64BIT
CATALYST_RESULT athrs_system_get_physical_memory(CATALYST_ULONG* size) {
    *size = 0;
#if TARGET_PLATFORM_DARWIN
    uint64_t bytes = 0;
    size_t extent = sizeof(bytes);
    if (sysctlbyname("hw.memsize", &bytes, &extent, 0, 0) != 0)
        return catalyst::RESULT(athrs_native_error(errno), 0x03, 0x01, 0);
    if (extent != sizeof(bytes) || !bytes)
        return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT, 0x03, 0x02, 0);
    *size = (CATALYST_ULONG) bytes;
#else
    struct sysinfo info;
    if (sysinfo(&info) != 0)
        return catalyst::RESULT(athrs_native_error(errno), 0x03, 0x01, 0);
    if (!info.totalram || !info.mem_unit)
        return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT, 0x03, 0x02, 0);
    CATALYST_ULONG units = (CATALYST_ULONG) info.totalram;
    CATALYST_ULONG unit = (CATALYST_ULONG) info.mem_unit;
    if (units > CATALYST_ULONG_MAX / unit)
        return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x03, 0x03, 0);
    *size = units * unit;
#endif
    return catalyst::RESULT(CATALYST_STATUS_CODE_SUCCESS, 0x03, 0x04, 0);
}
#endif
