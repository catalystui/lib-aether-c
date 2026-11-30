#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
#include "cmakecfg.h"
#if TARGET_PLATFORM_LINUX
#include "athidlib.internal.hpp"
#include "athidlib.h"
#include "catalyst.hpp"
#include "catmmlib.h"
#include <sys/utsname.h>
#include <errno.h>
#include "athidlib.internal.linux.hpp"
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

using namespace catalyst;


/* -------------------------------------------------------------------------------------------------
 * Native text retrieval
 * ------------------------------------------------------------------------------------------------- */

static STATUS_CODE athid_errno_status(int error) {
    switch (error) {
        case EACCES:
        case EPERM: return STATUS_CODE_ERROR_ACCESS_DENIED;
        case ENOENT: return STATUS_CODE_ERROR_NOT_FOUND;
        case ENOSYS: return STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED;
        case EINTR: return STATUS_CODE_ERROR_INTERRUPTED;
        case ENOMEM: return STATUS_CODE_ERROR_ALLOCATION_FAILED;
        default: return STATUS_CODE_ERROR_IO_ERROR;
    }
}

/* -------------------------------------------------------------------------------------------------
 * Linux distribution identification
 * ------------------------------------------------------------------------------------------------- */

/* Decode one os-release assignment in place. Never execute the file or expand
 * variables. Quoted and escaped shell characters are treated as data. */
static BOOL athid_os_release_value(char* value) {
    char* source = value;
    char* destination = value;
    char quote = 0;
    BOOL closed = FALSE;
    if (*source == '\'' || *source == '"') quote = *source++;
    while (*source != 0) {
        char character = *source++;
        if (quote != 0 && character == quote) {
            closed = TRUE;
            break;
        }
        if (quote == 0 && (character == ' ' || character == '\t')) {
            --source;
            break;
        }
        if (quote != '\'' && character == '\\') {
            if (*source == 0) return FALSE;
            if (quote == '"' && *source != '"' && *source != '\\' &&
                *source != '$' && *source != '\x60') {
                *destination++ = character;
                continue;
            }
            character = *source++;
        } else if (quote != '\'' && (character == '$' || character == '\x60')) {
            return FALSE;
        } else if (quote == 0 && (character == '\'' || character == '"')) {
            return FALSE;
        }
        *destination++ = character;
    }
    if (quote != 0 && !closed) return FALSE;
    if (*source != 0) {
        if (*source != ' ' && *source != '\t') return FALSE;
        while (*source == ' ' || *source == '\t') ++source;
        if (*source != 0 && *source != '#') return FALSE;
    }
    *destination = 0;
    return TRUE;
}

static CATALYST_RESULT athid_distribution(ATHIDLIB_FIELD field, UTF8W output, NUINT capacity, NUINT* required) {
    CONTEXT_CODE context = (CONTEXT_CODE) field;
    int file = open("/etc/os-release", O_RDONLY);
    if (file < 0 && errno == ENOENT) file = open("/usr/lib/os-release", O_RDONLY);
    if (file < 0) return RESULT(athid_errno_status(errno), context, 0x10, 0);

    /* Most os-release files fit on the stack; larger files grow through Core. */
    char local[4096];
    CATMMLIB_POINTERW storage = 0;
    char* data = local;
    NUINT extent = (NUINT) sizeof(local);
    NUINT length = 0;
    RESULT result(STATUS_CODE_SUCCESS, context, 0x01, 0);
    for (;;) {
        if (length == extent - (NUINT) 1) {
            if (extent == CATALYST_NUINT_MAX) {
                result = RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, 0x1D, 0);
                break;
            }
            NUINT next = extent > CATALYST_NUINT_MAX / (NUINT) 2
                ? CATALYST_NUINT_MAX : extent * (NUINT) 2;
            BOOL first = storage == 0 ? TRUE : FALSE;
            RESULT grown = catmm_realloc(&storage, next);
            if (!status_code_is_success(grown.status)) {
                result = RESULT(grown.status, context, 0x1E, grown.detail);
                break;
            }
            if (first) catmm_copy(storage, local, length);
            data = (char*) storage;
            extent = next;
        }
        NUINT available = extent - length - (NUINT) 1;
        /* Bound a native read to a small representable count. */
        if (available > (NUINT) sizeof(local)) available = (NUINT) sizeof(local);
        ssize_t count = read(file, data + length, (size_t) available);
        if (count < 0) {
            result = RESULT(athid_errno_status(errno), context, 0x11, 0);
            break;
        }
        if (count == 0) break;
        length += (NUINT) count;
    }
    if (close(file) != 0 && status_code_is_success(result.status)) {
        result = RESULT(athid_errno_status(errno), context, 0x12, 0);
    }
    if (status_code_is_success(result.status)) {
        data[length] = 0;
        const char* key = field == ATHIDLIB_FIELD_DISTRIBUTION ? "NAME" : "VERSION_ID";
        NUINT keyLength = field == ATHIDLIB_FIELD_DISTRIBUTION ? (NUINT) 4 : (NUINT) 10;
        char* found = 0;
        NUINT begin = 0;
        while (begin < length) {
            NUINT end = begin;
            while (end < length && data[end] != '\n') {
                if (data[end] == 0) {
                    result = RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, context, 0x20, 0);
                    break;
                }
                ++end;
            }
            if (!status_code_is_success(result.status)) break;
            NUINT next = end < length ? end + (NUINT) 1 : end;
            while (end > begin && data[end - (NUINT) 1] == '\r') --end;
            data[end] = 0;
            if (end - begin > keyLength && data[begin + keyLength] == '=' &&
                catmm_equals(data + begin, key, keyLength)) {
                char* value = data + begin + keyLength + (NUINT) 1;
                if (!athid_os_release_value(value)) {
                    result = RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, context, 0x21, 0);
                    break;
                }
                found = value; /* Last assignment wins. */
            }
            begin = next;
        }
        if (status_code_is_success(result.status)) {
            if (found == 0) result = RESULT(STATUS_CODE_ERROR_NOT_FOUND, context, 0x13, 0);
            else result = athid_copy(field, found, output, capacity, required);
        }
    }
    return athid_release(storage, result, 0x22, required);
}

/* -------------------------------------------------------------------------------------------------
 * System identification
 * ------------------------------------------------------------------------------------------------- */

CATALYST_RESULT athid_platform_get(ATHIDLIB_FIELD field, UTF8W output, NUINT capacity, NUINT* required) {
    CONTEXT_CODE context = (CONTEXT_CODE) field;
    if (field == ATHIDLIB_FIELD_DISTRIBUTION || field == ATHIDLIB_FIELD_DISTRIBUTION_VERSION) {
        return athid_distribution(field, output, capacity, required);
    }
    struct utsname system;
    if (uname(&system) != 0) return RESULT(athid_errno_status(errno), context, 0x19, 0);
    switch (field) {
        case ATHIDLIB_FIELD_NAME: return athid_copy(field, system.sysname, output, capacity, required);
        case ATHIDLIB_FIELD_VERSION: return athid_copy(field, system.release, output, capacity, required);
        case ATHIDLIB_FIELD_HOSTNAME: return athid_copy(field, system.nodename, output, capacity, required);
        default: return RESULT(STATUS_CODE_FATAL_INVARIANT_VIOLATION, context, 0x1A, 0);
    }
}

ATHIDLIB_SYSTEM athid_system_get_type(void) {
    return ATHIDLIB_SYSTEM_LINUX;
}

ATHIDLIB_DISPLAY_SERVER athid_system_get_display_server(void) {
    /* Prefer Wayland when XWayland also advertises an X11 endpoint. */
    if (athid_linux_wayland_is_advertised()) return ATHIDLIB_DISPLAY_SERVER_WAYLAND;
    if (athid_linux_x11_is_advertised()) return ATHIDLIB_DISPLAY_SERVER_X11;
    const char* session = getenv("XDG_SESSION_TYPE");
    if (session == 0 || *session == 0) return ATHIDLIB_DISPLAY_SERVER_HEADLESS;
    static const ATHIDLIB_NATIVE_IDENTIFIER identifiers[] = {
        { "tty", (NUINT) (sizeof("tty") - 1), ATHIDLIB_DISPLAY_SERVER_HEADLESS },
        { "wayland", (NUINT) (sizeof("wayland") - 1), ATHIDLIB_DISPLAY_SERVER_WAYLAND },
        { "x11", (NUINT) (sizeof("x11") - 1), ATHIDLIB_DISPLAY_SERVER_X11 },
        { "unspecified", (NUINT) (sizeof("unspecified") - 1), ATHIDLIB_DISPLAY_SERVER_UNKNOWN }
    };
    return athid_identify_native(session, identifiers, (NUINT) (sizeof(identifiers) / sizeof(identifiers[0])), ATHIDLIB_DISPLAY_SERVER_UNSUPPORTED);
}

ATHIDLIB_ARCHITECTURE athid_system_get_architecture(void) {
    struct utsname system;
    if (uname(&system) != 0 || !system.machine[0]) return ATHIDLIB_ARCHITECTURE_UNKNOWN;
    return athid_architecture_from_name(system.machine);
}

#endif /* TARGET_PLATFORM_LINUX */
