#include "athrslib.h"
#include "catalyst.hpp"
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

static catalyst::STATUS_CODE athrs_native_error(DWORD error) {
    switch (error) {
        case ERROR_ACCESS_DENIED: return CATALYST_STATUS_CODE_ERROR_ACCESS_DENIED;
        case ERROR_NOT_SUPPORTED: case ERROR_CALL_NOT_IMPLEMENTED: return CATALYST_STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED;
        case ERROR_NOT_ENOUGH_MEMORY: case ERROR_OUTOFMEMORY: return CATALYST_STATUS_CODE_ERROR_ALLOCATION_FAILED;
        default: return CATALYST_STATUS_CODE_ERROR_IO_ERROR;
    }
}

CATALYST_RESULT athrs_system_get_processor_count(CATALYST_NUINT* count) {
    *count = 0;
    DWORD native_count = 0;
    /* Processor groups were introduced in Windows 7. Resolve the API
     * dynamically so older supported systems retain their native fallback. */
    typedef DWORD (WINAPI *ActiveCount)(WORD);
    HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
    if (!kernel) return catalyst::RESULT(athrs_native_error(GetLastError()), 0x01, 0x41, 0);
    ActiveCount active = (ActiveCount) GetProcAddress(kernel, "GetActiveProcessorCount");
    if (active) {
        native_count = active((WORD) 0xFFFF);
        if (!native_count) return catalyst::RESULT(athrs_native_error(GetLastError()), 0x01, 0x42, 0);
    } else {
        SYSTEM_INFO info;
        GetNativeSystemInfo(&info);
        native_count = info.dwNumberOfProcessors;
        if (!native_count) return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x43, 0);
    }
    if (native_count > CATALYST_NUINT_MAX)
        return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x01, 0x44, 0);
    *count = (CATALYST_NUINT) native_count;
    return catalyst::RESULT(CATALYST_STATUS_CODE_SUCCESS, 0x01, 0x45, 0);
}

CATALYST_RESULT athrs_system_get_page_size(CATALYST_NUINT* size) {
    *size = 0;
    SYSTEM_INFO info;
    GetNativeSystemInfo(&info);
    if (!info.dwPageSize) return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT, 0x02, 0x41, 0);
    if (info.dwPageSize > CATALYST_NUINT_MAX)
        return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x02, 0x42, 0);
    *size = (CATALYST_NUINT) info.dwPageSize;
    return catalyst::RESULT(CATALYST_STATUS_CODE_SUCCESS, 0x02, 0x43, 0);
}

#if CATALYST_SUPPORTS_64BIT
CATALYST_RESULT athrs_system_get_physical_memory(CATALYST_ULONG* size) {
    *size = 0;
    MEMORYSTATUSEX info;
    info.dwLength = sizeof(info);
    if (!GlobalMemoryStatusEx(&info))
        return catalyst::RESULT(athrs_native_error(GetLastError()), 0x03, 0x41, 0);
    if (!info.ullTotalPhys) return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT, 0x03, 0x42, 0);
    *size = (CATALYST_ULONG) info.ullTotalPhys;
    return catalyst::RESULT(CATALYST_STATUS_CODE_SUCCESS, 0x03, 0x44, 0);
}
#endif
