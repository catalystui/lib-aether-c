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
 * Linux distribution identification
 * ------------------------------------------------------------------------------------------------- */

/* Decode one os-release assignment in place. Never execute the file or expand
 * variables. Quoted and escaped shell characters are treated as data. */
static catalyst::BOOL athid_os_release_value(char* value) {
    char* source = value;
    char* destination = value;
    char quote = 0;
    catalyst::BOOL closed = catalyst::FALSE;
    if (*source == '\'' || *source == '"') quote = *source++;
    while (*source != 0) {
        char character = *source++;
        if (quote != 0 && character == quote) {
            closed = catalyst::TRUE;
            break;
        }
        if (quote == 0 && (character == ' ' || character == '\t')) {
            --source;
            break;
        }
        if (quote != '\'' && character == '\\') {
            if (*source == 0) return catalyst::FALSE;
            if (quote == '"' && *source != '"' && *source != '\\' &&
                *source != '$' && *source != '\x60') {
                *destination++ = character;
                continue;
            }
            character = *source++;
        } else if (quote != '\'' && (character == '$' || character == '\x60')) {
            return catalyst::FALSE;
        } else if (quote == 0 && (character == '\'' || character == '"')) {
            return catalyst::FALSE;
        }
        *destination++ = character;
    }
    if (quote != 0 && !closed) return catalyst::FALSE;
    if (*source != 0) {
        if (*source != ' ' && *source != '\t') return catalyst::FALSE;
        while (*source == ' ' || *source == '\t') ++source;
        if (*source != 0 && *source != '#') return catalyst::FALSE;
    }
    *destination = 0;
    return catalyst::TRUE;
}

static CATALYST_RESULT athid_distribution(ATHIDLIB_FIELD field, catalyst::UTF8W output,
    catalyst::NUINT capacity, catalyst::NUINT* required) {
    catalyst::CONTEXT_CODE context = (catalyst::CONTEXT_CODE) field;
    int file = open("/etc/os-release", O_RDONLY);
    if (file < 0 && errno == ENOENT) file = open("/usr/lib/os-release", O_RDONLY);
    if (file < 0) return catalyst::RESULT(athid_errno_status(errno), context, 0x10, 0);

    /* Most os-release files fit on the stack; larger files grow through Core. */
    char local[4096];
    CATMMLIB_POINTERW storage = 0;
    char* data = local;
    catalyst::NUINT extent = (catalyst::NUINT) sizeof(local);
    catalyst::NUINT length = 0;
    catalyst::RESULT result(catalyst::STATUS_CODE_SUCCESS, context, 0x01, 0);
    for (;;) {
        if (length == extent - (catalyst::NUINT) 1) {
            if (extent == CATALYST_NUINT_MAX) {
                result = catalyst::RESULT(catalyst::STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, 0x1D, 0);
                break;
            }
            catalyst::NUINT next = extent > CATALYST_NUINT_MAX / (catalyst::NUINT) 2
                ? CATALYST_NUINT_MAX : extent * (catalyst::NUINT) 2;
            catalyst::BOOL first = storage == 0 ? catalyst::TRUE : catalyst::FALSE;
            catalyst::RESULT grown = catmm_realloc(&storage, next);
            if (!catalyst::status_code_is_success(grown.status)) {
                result = catalyst::RESULT(grown.status, context, 0x1E, grown.detail);
                break;
            }
            if (first) catmm_copy(storage, local, length);
            data = (char*) storage;
            extent = next;
        }
        catalyst::NUINT available = extent - length - (catalyst::NUINT) 1;
        /* Bound a native read to a small representable count. */
        if (available > (catalyst::NUINT) sizeof(local)) available = (catalyst::NUINT) sizeof(local);
        ssize_t count = read(file, data + length, (size_t) available);
        if (count < 0) {
            result = catalyst::RESULT(athid_errno_status(errno), context, 0x11, 0);
            break;
        }
        if (count == 0) break;
        length += (catalyst::NUINT) count;
    }
    if (close(file) != 0 && catalyst::status_code_is_success(result.status)) {
        result = catalyst::RESULT(athid_errno_status(errno), context, 0x12, 0);
    }
    if (catalyst::status_code_is_success(result.status)) {
        data[length] = 0;
        const char* key = field == ATHIDLIB_FIELD_DISTRIBUTION ? "NAME" : "VERSION_ID";
        catalyst::NUINT keyLength = field == ATHIDLIB_FIELD_DISTRIBUTION ? (catalyst::NUINT) 4 : (catalyst::NUINT) 10;
        char* found = 0;
        catalyst::NUINT begin = 0;
        while (begin < length) {
            catalyst::NUINT end = begin;
            while (end < length && data[end] != '\n') {
                if (data[end] == 0) {
                    result = catalyst::RESULT(catalyst::STATUS_CODE_ERROR_MALFORMED_INPUT, context, 0x20, 0);
                    break;
                }
                ++end;
            }
            if (!catalyst::status_code_is_success(result.status)) break;
            catalyst::NUINT next = end < length ? end + (catalyst::NUINT) 1 : end;
            while (end > begin && data[end - (catalyst::NUINT) 1] == '\r') --end;
            data[end] = 0;
            if (end - begin > keyLength && data[begin + keyLength] == '=' &&
                catmm_compare(data + begin, key, keyLength) == 0) {
                char* value = data + begin + keyLength + (catalyst::NUINT) 1;
                if (!athid_os_release_value(value)) {
                    result = catalyst::RESULT(catalyst::STATUS_CODE_ERROR_MALFORMED_INPUT, context, 0x21, 0);
                    break;
                }
                found = value; /* Last assignment wins. */
            }
            begin = next;
        }
        if (catalyst::status_code_is_success(result.status)) {
            if (found == 0) result = catalyst::RESULT(catalyst::STATUS_CODE_ERROR_NOT_FOUND, context, 0x13, 0);
            else result = athid_copy(field, found, output, capacity, required);
        }
    }
    return athid_release(storage, result, 0x22, required);
}

/* -------------------------------------------------------------------------------------------------
 * System identification
 * ------------------------------------------------------------------------------------------------- */

CATALYST_RESULT athid_platform_get(ATHIDLIB_FIELD field, catalyst::UTF8W output,
    catalyst::NUINT capacity, catalyst::NUINT* required) {
    catalyst::CONTEXT_CODE context = (catalyst::CONTEXT_CODE) field;
    if (field == ATHIDLIB_FIELD_DISTRIBUTION || field == ATHIDLIB_FIELD_DISTRIBUTION_VERSION) {
        return athid_distribution(field, output, capacity, required);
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
    return ATHIDLIB_SYSTEM_LINUX;
}

ATHIDLIB_DISPLAY_SERVER athid_system_get_display_server(void) {
    /* Prefer Wayland when XWayland also advertises an X11 endpoint. */
    if (athid_linux_wayland_is_advertised()) return ATHIDLIB_DISPLAY_SERVER_WAYLAND;
    if (athid_linux_x11_is_advertised()) return ATHIDLIB_DISPLAY_SERVER_X11;
    const char* session = getenv("XDG_SESSION_TYPE");
    if (session == 0 || *session == 0 || athid_equals(session, "tty"))
        return ATHIDLIB_DISPLAY_SERVER_HEADLESS;
    if (athid_equals(session, "wayland")) return ATHIDLIB_DISPLAY_SERVER_WAYLAND;
    if (athid_equals(session, "x11")) return ATHIDLIB_DISPLAY_SERVER_X11;
    if (athid_equals(session, "unspecified")) return ATHIDLIB_DISPLAY_SERVER_UNKNOWN;
    return ATHIDLIB_DISPLAY_SERVER_UNSUPPORTED;
}

ATHIDLIB_ARCHITECTURE athid_system_get_architecture(void) {
    struct utsname system;
    if (uname(&system) != 0 || !system.machine[0]) return ATHIDLIB_ARCHITECTURE_UNKNOWN;
    return athid_architecture_from_name(system.machine);
}

#endif /* TARGET_PLATFORM_LINUX */
