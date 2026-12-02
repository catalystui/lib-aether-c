#include "cmakecfg.h"
#if TARGET_PLATFORM_WIN32
#include "athidlib.internal.hpp"
#include "athidlib.h"
#include "catalyst.hpp"
#include "catmmlib.h"
#include "cattelib.h"
#include "catcvlib.h"
#if !CATALYST_SUPPORTS_32BIT
#error "ATHIDLIB Win32 requires Catalyst 32-bit numeric support."
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

using namespace catalyst;


/* -------------------------------------------------------------------------------------------------
 * Native text retrieval
 * ------------------------------------------------------------------------------------------------- */

static STATUS_CODE athid_win32_status(DWORD error) {
    switch (error) {
        case ERROR_ACCESS_DENIED: return STATUS_CODE_ERROR_ACCESS_DENIED;
        case ERROR_FILE_NOT_FOUND:
        case ERROR_PATH_NOT_FOUND: return STATUS_CODE_ERROR_NOT_FOUND;
        case ERROR_NOT_SUPPORTED:
        case ERROR_CALL_NOT_IMPLEMENTED:
        case ERROR_PROC_NOT_FOUND: return STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED;
        case ERROR_NOT_ENOUGH_MEMORY:
        case ERROR_OUTOFMEMORY: return STATUS_CODE_ERROR_ALLOCATION_FAILED;
        case ERROR_NO_UNICODE_TRANSLATION: return STATUS_CODE_ERROR_MALFORMED_INPUT;
        case ERROR_MORE_DATA: return STATUS_CODE_ERROR_INTERRUPTED;
        default: return STATUS_CODE_ERROR_IO_ERROR;
    }
}

/* Translate native UTF-16 units explicitly; CATSTLIB owns UTF-8 construction. */
static CATALYST_RESULT athid_copy(ATHIDLIB_FIELD field, const WCHAR* value, UTF8W output, NUINT capacity, NUINT* required) {
    CONTEXT_CODE context = (CONTEXT_CODE) field;
    if (*value == 0) return RESULT(STATUS_CODE_ERROR_NOT_FOUND, context, 0x46, 0);
    CATSTLIB_STRING* string = 0;
    RESULT allocated = catst_string_alloc(&string);
    if (!status_code_is_success(allocated.status)) return RESULT(allocated.status, context, 0x74, allocated.detail);
    RESULT result;
    while (*value != 0) {
        UTF16LE_CODE_UNIT units[2];
        units[0] = UTF16LE_CODE_UNIT((catalyst::BYTE) (*value >> 8), (catalyst::BYTE) *value);
        if (*value >= 0xD800 && *value <= 0xDBFF) {
            units[1] = UTF16LE_CODE_UNIT((catalyst::BYTE) (value[1] >> 8), (catalyst::BYTE) value[1]);
        }
        CODEPOINT codepoint;
        NUINT consumed;
        RESULT decoded = catte_utf16le_decode(units, &codepoint, &consumed);
        if (!status_code_is_success(decoded.status)) {
            result = RESULT(decoded.status, context, 0x48, decoded.detail);
            break;
        }
        RESULT appended = catst_string_append_codepoint(string, codepoint);
        if (!status_code_is_success(appended.status)) {
            if (appended.status == STATUS_CODE_ERROR_INVALID_ARGUMENT) result = RESULT(STATUS_CODE_FATAL_INVARIANT_VIOLATION, context, 0x4A, 0);
            else result = RESULT(appended.status, context, 0x75, appended.detail);
            break;
        }
        value += consumed;
    }
    if (*value == 0) result = athid_copy_string(field, string, output, capacity, required);
    return athid_release_string(&string, result, 0x76, required);
}

/* -------------------------------------------------------------------------------------------------
 * Native system identification
 * ------------------------------------------------------------------------------------------------- */

/* RtlGetVersion reports the running NT version independently of application manifests. */
static STATUS_CODE athid_version(OSVERSIONINFOEXW* version) {
    typedef ::LONG (WINAPI *VersionFunction)(OSVERSIONINFOW*);
    HMODULE module = GetModuleHandleW(L"ntdll.dll");
    if (module == 0) return athid_win32_status(GetLastError());
    VersionFunction function = (VersionFunction) GetProcAddress(module, "RtlGetVersion");
    if (function == 0) return STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED;
    catmm_fill(version, 0, (NUINT) sizeof(*version));
    version->dwOSVersionInfoSize = sizeof(*version);
    return function((OSVERSIONINFOW*) version) == 0 ? STATUS_CODE_SUCCESS : STATUS_CODE_ERROR_IO_ERROR;
}

static CATALYST_RESULT athid_kernel_version(ATHIDLIB_FIELD field, UTF8W output, NUINT capacity, NUINT* required) {
    OSVERSIONINFOEXW version;
    STATUS_CODE status = athid_version(&version);
    if (status != STATUS_CODE_SUCCESS) {
        return RESULT(status, (CONTEXT_CODE) field, 0x50, 0);
    }
    const catalyst::UINT components[] = { (catalyst::UINT) version.dwMajorVersion, (catalyst::UINT) version.dwMinorVersion, (catalyst::UINT) version.dwBuildNumber };
    UTF8_CODE_UNIT value[33]; /* Three 32-bit unsigned values, two separators, terminator. */
    NUINT used = 0;
    for (NUINT i = 0; i < (NUINT) 3; ++i) {
        RESULT formatted = catcv_uint_to_utf8(components[i], CATCVLIB_FORMAT_DEFAULT, 0, value + used, (NUINT) sizeof(value) - used);
        /* Default formatting and the reserved capacity guarantee conversion. */
        if (!status_code_is_success(formatted.status)) return RESULT(STATUS_CODE_FATAL_INVARIANT_VIOLATION, (CONTEXT_CODE) field, 0x77, 0);
        while (value[used] != 0) ++used;
        if (i != (NUINT) 2) value[used++] = '.';
    }
    return athid_copy_utf8(field, value, output, capacity, required);
}

static CATALYST_RESULT athid_registry(ATHIDLIB_FIELD field, UTF8W output, NUINT capacity, NUINT* required) {
    CONTEXT_CODE context = (CONTEXT_CODE) field;
    HKEY key = 0;
    ::LONG error = RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", 0, KEY_QUERY_VALUE | KEY_WOW64_64KEY, &key);
    if (error != ERROR_SUCCESS) return RESULT(athid_win32_status((DWORD) error), context, 0x51, 0);

    const WCHAR* name = field == ATHIDLIB_FIELD_DISTRIBUTION ? L"ProductName" : L"DisplayVersion";
    DWORD type = 0;
    DWORD bytes = 0;
    error = RegQueryValueExW(key, name, 0, &type, 0, &bytes);
    if (error == ERROR_FILE_NOT_FOUND && field == ATHIDLIB_FIELD_DISTRIBUTION_VERSION) {
        name = L"ReleaseId";
        error = RegQueryValueExW(key, name, 0, &type, 0, &bytes);
    }
    if (error != ERROR_SUCCESS) {
        RegCloseKey(key);
        return RESULT(athid_win32_status((DWORD) error), context, 0x52, 0);
    }
    if (type != REG_SZ || bytes == 0 || bytes % sizeof(WCHAR) != 0) {
        RegCloseKey(key);
        return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, context, 0x53, 0);
    }
    if ((SIZE_T) bytes > (SIZE_T) -1 - sizeof(WCHAR)) {
        RegCloseKey(key);
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, 0x54, 0);
    }
    DWORD allocated = bytes;
    WCHAR local[256];
    WCHAR* value = local;
    CATMMLIB_POINTERW storage = 0;
    if ((SIZE_T) bytes + sizeof(WCHAR) > sizeof(local)) {
        RESULT allocation = catmm_alloc(&storage, (NUINT) ((SIZE_T) bytes + sizeof(WCHAR)));
        if (!status_code_is_success(allocation.status)) {
            RegCloseKey(key);
            return RESULT(allocation.status, context, 0x55, allocation.detail);
        }
        value = (WCHAR*) storage;
    }
    error = RegQueryValueExW(key, name, 0, &type, (::BYTE*) value, &bytes);
    ::LONG closeError = RegCloseKey(key);
    RESULT result;
    if (error != ERROR_SUCCESS || closeError != ERROR_SUCCESS) {
        result = RESULT(athid_win32_status((DWORD) (error != ERROR_SUCCESS ? error : closeError)), context, 0x56, 0);
    } else if (type != REG_SZ || bytes > allocated || bytes % sizeof(WCHAR) != 0) {
        result = RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, context, 0x57, 0);
    } else {
        SIZE_T units = bytes / sizeof(WCHAR);
        value[units] = 0; /* Registry strings are not guaranteed terminated. */
        SIZE_T i = 0;
        while (i < units && value[i] != 0) ++i;
        if (i < units && i + 1 != units) {
            result = RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, context, 0x5F, 0);
        } else {
            if (field == ATHIDLIB_FIELD_DISTRIBUTION) {
                /* Windows 11 can retain the Windows 10 ProductName. */
                OSVERSIONINFOEXW version;
                if (i >= 10 && catmm_equals(value, L"Windows 10", (NUINT) (10 * sizeof(WCHAR))) &&
                    athid_version(&version) == STATUS_CODE_SUCCESS && version.wProductType == VER_NT_WORKSTATION &&
                    version.dwMajorVersion == 10 && version.dwBuildNumber >= 22000) {
                    value[9] = L'1';
                }
            }
            result = athid_copy(field, value, output, capacity, required);
        }
    }
    return athid_release(storage, result, 0x60, required);
}

static CATALYST_RESULT athid_hostname(ATHIDLIB_FIELD field, UTF8W output, NUINT capacity, NUINT* required) {
    CONTEXT_CODE context = (CONTEXT_CODE) field;
    WCHAR local[256];
    DWORD length = (DWORD) (sizeof(local) / sizeof(WCHAR));
    if (GetComputerNameExW(ComputerNameDnsHostname, local, &length)) {
        if (length >= sizeof(local) / sizeof(WCHAR) || local[length] != 0) {
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, context, 0x62, 0);
        }
        for (DWORD i = 0; i < length; ++i) {
            if (local[i] == 0) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, context, 0x64, 0);
        }
        return athid_copy(field, local, output, capacity, required);
    }
    DWORD error = GetLastError();
    if (error != ERROR_MORE_DATA) return RESULT(athid_win32_status(error), context, 0x58, 0);
    if (length == 0) return RESULT(STATUS_CODE_ERROR_NOT_FOUND, context, 0x59, 0);
    if ((SIZE_T) length > (SIZE_T) -1 / sizeof(WCHAR)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, 0x5A, 0);
    }
    CATMMLIB_POINTERW storage = 0;
    RESULT allocation = catmm_alloc(&storage, (NUINT) ((SIZE_T) length * sizeof(WCHAR)));
    if (!status_code_is_success(allocation.status)) {
        return RESULT(allocation.status, context, 0x5B, allocation.detail);
    }
    WCHAR* value = (WCHAR*) storage;
    DWORD allocated = length;
    RESULT result;
    if (!GetComputerNameExW(ComputerNameDnsHostname, value, &length)) {
        result = RESULT(athid_win32_status(GetLastError()), context, 0x5C, 0);
    } else if (length >= allocated || value[length] != 0) {
        result = RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, context, 0x63, 0);
    } else {
        DWORD i = 0;
        while (i < length && value[i] != 0) ++i;
        if (i != length) result = RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, context, 0x65, 0);
        else result = athid_copy(field, value, output, capacity, required);
    }
    return athid_release(storage, result, 0x61, required);
}

ATHIDLIB_SYSTEM athid_system_get_type(void) {
    return ATHIDLIB_SYSTEM_WINDOWS;
}

ATHIDLIB_DISPLAY_SERVER athid_system_get_display_server(void) {
    return ATHIDLIB_DISPLAY_SERVER_WIN32;
}

ATHIDLIB_ARCHITECTURE athid_system_get_architecture(void) {
    typedef ::BOOL (WINAPI *Wow64Function)(HANDLE, ::USHORT*, ::USHORT*);
    HMODULE module = GetModuleHandleW(L"kernel32.dll");
    Wow64Function function = module == 0 ? 0 : (Wow64Function) GetProcAddress(module, "IsWow64Process2");
    if (function != 0) {
        ::USHORT process = 0, native = 0;
        if (!function(GetCurrentProcess(), &process, &native)) return ATHIDLIB_ARCHITECTURE_UNKNOWN;
        switch (native) {
            case 0x014C: return ATHIDLIB_ARCHITECTURE_X86;
            case 0x8664: return ATHIDLIB_ARCHITECTURE_X64;
            case 0x01C0:
            case 0x01C4: return ATHIDLIB_ARCHITECTURE_ARM;
            case 0xAA64: return ATHIDLIB_ARCHITECTURE_ARM64;
            case 0: return ATHIDLIB_ARCHITECTURE_UNKNOWN;
            default: return ATHIDLIB_ARCHITECTURE_UNSUPPORTED;
        }
    }
    SYSTEM_INFO information;
    GetNativeSystemInfo(&information);
    switch (information.wProcessorArchitecture) {
        case PROCESSOR_ARCHITECTURE_INTEL: return ATHIDLIB_ARCHITECTURE_X86;
        case PROCESSOR_ARCHITECTURE_AMD64: return ATHIDLIB_ARCHITECTURE_X64;
        case PROCESSOR_ARCHITECTURE_ARM: return ATHIDLIB_ARCHITECTURE_ARM;
        case 12: return ATHIDLIB_ARCHITECTURE_ARM64;
        case PROCESSOR_ARCHITECTURE_UNKNOWN: return ATHIDLIB_ARCHITECTURE_UNKNOWN;
        default: return ATHIDLIB_ARCHITECTURE_UNSUPPORTED;
    }
}

/* -------------------------------------------------------------------------------------------------
 * System identification
 * ------------------------------------------------------------------------------------------------- */

CATALYST_RESULT athid_platform_get(ATHIDLIB_FIELD field, UTF8W output, NUINT capacity, NUINT* required) {
    switch (field) {
        case ATHIDLIB_FIELD_NAME: return athid_copy_utf8(field, (UTF8) "Windows NT", output, capacity, required);
        case ATHIDLIB_FIELD_VERSION: return athid_kernel_version(field, output, capacity, required);
        case ATHIDLIB_FIELD_DISTRIBUTION:
        case ATHIDLIB_FIELD_DISTRIBUTION_VERSION: return athid_registry(field, output, capacity, required);
        case ATHIDLIB_FIELD_HOSTNAME: return athid_hostname(field, output, capacity, required);
        default: return RESULT(STATUS_CODE_FATAL_INVARIANT_VIOLATION, (CONTEXT_CODE) field, 0x5E, 0);
    }
}

#endif /* TARGET_PLATFORM_WIN32 */
