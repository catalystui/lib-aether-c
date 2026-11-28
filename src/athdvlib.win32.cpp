#include "athdvlib.native.hpp"
#include "athdvlib.win32.hpp"
#include <setupapi.h>

static void athdv_win_string(const WCHAR* value, catalyst::NUINT units, ATHDVLIB_NATIVE_TEXT* text) {
    text->status = athdv_win_utf8(value, units, text->value, sizeof(text->value));
}
static void athdv_win_property(HDEVINFO list, SP_DEVINFO_DATA* info, DWORD property, ATHDVLIB_NATIVE_TEXT* text) {
    WCHAR value[1024]; DWORD type = 0, bytes = 0;
    catmm_fill(value, 0, sizeof(value));
    if (!SetupDiGetDeviceRegistryPropertyW(list, info, property, &type, (PBYTE) value, sizeof(value), &bytes)) {
        DWORD e = GetLastError();
        text->status = e == ERROR_INVALID_DATA ? CATALYST_STATUS_CODE_ERROR_NOT_FOUND : athdv_win_error(e);
        return;
    }
    if (type != REG_SZ || bytes % sizeof(WCHAR) || bytes > sizeof(value)) { text->status = CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT; return; }
    athdv_win_string(value, bytes / sizeof(WCHAR), text);
}
static void athdv_win_metadata(HDEVINFO list, SP_DEVINFO_DATA* info, ATHDVLIB_DEVICE* d) {
    athdv_win_property(list, info, SPDRP_MFG, &d->manufacturer);
    athdv_win_property(list, info, SPDRP_DEVICEDESC, &d->product);
    athdv_win_property(list, info, SPDRP_FRIENDLYNAME, &d->descriptor);
    if (d->descriptor.status == CATALYST_STATUS_CODE_ERROR_NOT_FOUND) d->descriptor = d->product;
    WCHAR ids[4096]; DWORD type = 0, bytes = 0;
    d->hwid_scheme = (CATALYST_ASCII) "windows-pnp";
    if (!SetupDiGetDeviceRegistryPropertyW(list, info, SPDRP_HARDWAREID, &type, (PBYTE) ids, sizeof(ids), &bytes)) {
        DWORD e = GetLastError();
        if (e != ERROR_INVALID_DATA) d->hwid_status = athdv_win_error(e);
        return;
    }
    if (type != REG_MULTI_SZ || bytes % sizeof(WCHAR) || bytes > sizeof(ids)) { d->hwid_status = CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT; return; }
    catalyst::NUINT extent = bytes / sizeof(WCHAR), pos = 0, count = 0;
    while (pos < extent && ids[pos]) {
        catalyst::NUINT end = pos;
        while (end < extent && ids[end]) ++end;
        if (end == extent) { d->hwid_status = CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT; return; }
        if (count == 16) { d->hwid_status = CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW; return; }
        ++count; pos = end + 1;
    }
    if (pos == extent) { d->hwid_status = CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT; return; }
    if (!count) return;
    d->hwid_status = athdv_native_hwid_alloc(d, count);
    if (d->hwid_status != CATALYST_STATUS_CODE_SUCCESS) return;
    pos = 0;
    for (catalyst::NUINT j = 0; j < count; ++j) {
        catalyst::NUINT end = pos;
        while (ids[end]) ++end; /* Extents established above. */
        ATHDVLIB_NATIVE_TEXT* text = &d->hwids[j];
        athdv_win_string(ids + pos, end - pos + 1, text);
        if (text->status != CATALYST_STATUS_CODE_SUCCESS) { d->hwid_status = text->status; return; }
        ++d->hwid_count; pos = end + 1;
    }
}
static void athdv_win_hid(HANDLE handle, ATHDVLIB_DEVICE* d) {
    HIDP_CAPS caps;
    d->capability_status = athdv_win_caps(handle, &caps);
    if (d->capability_status == CATALYST_STATUS_CODE_SUCCESS) {
        d->input = caps.InputReportByteLength ? CATALYST_TRUE : CATALYST_FALSE;
        d->output = caps.OutputReportByteLength ? CATALYST_TRUE : CATALYST_FALSE;
        d->usage.page = (CATALYST_USHORT) caps.UsagePage; d->usage.usage = (CATALYST_USHORT) caps.Usage;
    }
    athdv_capability_add(d, "hid-usage", d->capability_status, &d->usage, sizeof(d->usage));
    WCHAR value[256];
    catmm_fill(value, 0, sizeof(value));
    if (HidD_GetManufacturerString(handle, value, sizeof(value))) athdv_win_string(value, 256, &d->manufacturer);
    catmm_fill(value, 0, sizeof(value));
    if (HidD_GetProductString(handle, value, sizeof(value))) athdv_win_string(value, 256, &d->product);
    catmm_fill(value, 0, sizeof(value));
    if (HidD_GetSerialNumberString(handle, value, sizeof(value))) athdv_win_string(value, 256, &d->serial);
}
static catalyst::STATUS_CODE athdv_win_scan_hid(ATHDVLIB_DEVICES* devices) {
    GUID guid;
    HidD_GetHidGuid(&guid);
    HDEVINFO list = SetupDiGetClassDevsW(&guid, 0, 0, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (list == INVALID_HANDLE_VALUE) return athdv_win_error(GetLastError());
    catalyst::STATUS_CODE status = CATALYST_STATUS_CODE_SUCCESS;
    for (DWORD index = 0; ; ++index) {
        SP_DEVINFO_DATA info; catmm_fill(&info, 0, sizeof(info)); info.cbSize = sizeof(info);
        /* Aligned native variable-size detail buffer, no unbounded stack cast. */
        union { SP_DEVICE_INTERFACE_DETAIL_DATA_W detail; CATALYST_BYTE bytes[8192]; } storage;
        SP_DEVICE_INTERFACE_DATA iface; catmm_fill(&iface, 0, sizeof(iface)); iface.cbSize = sizeof(iface);
        if (!SetupDiEnumDeviceInterfaces(list, 0, &guid, index, &iface)) {
            DWORD e = GetLastError(); if (e != ERROR_NO_MORE_ITEMS) status = athdv_win_error(e); break;
        }
        catmm_fill(&storage, 0, sizeof(storage)); storage.detail.cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
        if (!SetupDiGetDeviceInterfaceDetailW(list, &iface, &storage.detail, sizeof(storage), 0, &info)) {
            status = athdv_win_error(GetLastError()); break;
        }
        const WCHAR* identity = storage.detail.DevicePath;
        catalyst::NUINT units = (sizeof(storage) - ((const CATALYST_BYTE*) identity - storage.bytes)) / sizeof(WCHAR);
        ATHDVLIB_NATIVE_TEXT path;
        athdv_win_string(identity, units, &path);
        status = path.status;
        if (status == CATALYST_STATUS_CODE_SUCCESS)
            status = athdv_discovery_add(devices, "windows-hid", path.value, athdv_extent(path.value) + 1);
        if (status != CATALYST_STATUS_CODE_SUCCESS) break;
    }
    if (!SetupDiDestroyDeviceInfoList(list) && status == CATALYST_STATUS_CODE_SUCCESS) status = athdv_win_error(GetLastError());
    return status;
}
/* Resolve the exact monitor interface path, not a vendor/product substring. */
static catalyst::STATUS_CODE athdv_win_edid(HKEY key, ATHDVLIB_DISPLAY* display) {
    DWORD type = 0, size = 0;
    LSTATUS error = RegQueryValueExW(key, L"EDID", 0, &type, 0, &size);
    if (error != ERROR_SUCCESS) return athdv_win_error((DWORD) error);
    if (type != REG_BINARY) return CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT;
    if (!size) return CATALYST_STATUS_CODE_ERROR_NOT_FOUND;
    CATMMLIB_POINTERW memory = 0;
    catalyst::RESULT r = catmm_alloc(&memory, (catalyst::NUINT) size);
    if (!CATALYST_STATUS_CODE_IS_SUCCESS(r.status)) return r.status;
    display->bytes = (CATALYST_BYTE*) memory; /* Owned even if retrieval fails. */
    DWORD actual = size;
    error = RegQueryValueExW(key, L"EDID", 0, &type, (PBYTE) memory, &actual);
    if (error != ERROR_SUCCESS) return athdv_win_error((DWORD) error);
    if (type != REG_BINARY || actual > size) return CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT;
    if (!actual) return CATALYST_STATUS_CODE_ERROR_NOT_FOUND;
    display->size = (catalyst::NUINT) actual;
    return CATALYST_STATUS_CODE_SUCCESS;
}

static void athdv_win_monitor_metadata(const WCHAR* path, ATHDVLIB_DEVICE* d) {
    HDEVINFO list = SetupDiCreateDeviceInfoList(0, 0);
    if (list == INVALID_HANDLE_VALUE) { d->display.edid_status = athdv_win_error(GetLastError()); return; }
    SP_DEVICE_INTERFACE_DATA iface;
    SP_DEVINFO_DATA info;
    catmm_fill(&iface, 0, sizeof(iface)); iface.cbSize = sizeof(iface);
    catmm_fill(&info, 0, sizeof(info)); info.cbSize = sizeof(info);
    union { SP_DEVICE_INTERFACE_DETAIL_DATA_W detail; CATALYST_BYTE bytes[8192]; } storage;
    catmm_fill(&storage, 0, sizeof(storage)); storage.detail.cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
    if (!SetupDiOpenDeviceInterfaceW(list, path, 0, &iface) ||
        !SetupDiGetDeviceInterfaceDetailW(list, &iface, &storage.detail, sizeof(storage), 0, &info))
        d->display.edid_status = athdv_win_error(GetLastError());
    else {
        athdv_win_metadata(list, &info, d);
        HKEY key = SetupDiOpenDevRegKey(list, &info, DICS_FLAG_GLOBAL, 0, DIREG_DEV, KEY_QUERY_VALUE);
        if (key == INVALID_HANDLE_VALUE) d->display.edid_status = athdv_win_error(GetLastError());
        else {
            d->display.edid_status = athdv_win_edid(key, &d->display);
            LSTATUS closed = RegCloseKey(key);
            if (closed != ERROR_SUCCESS && d->display.edid_status == CATALYST_STATUS_CODE_SUCCESS)
                d->display.edid_status = athdv_win_error((DWORD) closed);
        }
    }
    if (!SetupDiDestroyDeviceInfoList(list) && d->display.edid_status == CATALYST_STATUS_CODE_SUCCESS)
        d->display.edid_status = athdv_win_error(GetLastError());
}

static catalyst::STATUS_CODE athdv_win_reference_text(const ATHDVLIB_REFERENCE* ref, WCHAR* text, int capacity) {
    catalyst::STATUS_CODE status = athdv_reference_text(ref);
    if (status != CATALYST_STATUS_CODE_SUCCESS) return status;
    if (ref->size > 2147483647U) return CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW;
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char*) ref->data, (int) ref->size, text, capacity))
        return athdv_win_error(GetLastError());
    return CATALYST_STATUS_CODE_SUCCESS;
}

static catalyst::STATUS_CODE athdv_win_resolve_hid(const WCHAR* path, ATHDVLIB_DEVICE* d) {
    HDEVINFO list = SetupDiCreateDeviceInfoList(0, 0);
    if (list == INVALID_HANDLE_VALUE) return athdv_win_error(GetLastError());
    SP_DEVICE_INTERFACE_DATA iface; catmm_fill(&iface, 0, sizeof(iface)); iface.cbSize = sizeof(iface);
    SP_DEVINFO_DATA info; catmm_fill(&info, 0, sizeof(info)); info.cbSize = sizeof(info);
    union { SP_DEVICE_INTERFACE_DETAIL_DATA_W detail; CATALYST_BYTE bytes[8192]; } storage;
    catmm_fill(&storage, 0, sizeof(storage)); storage.detail.cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
    GUID guid; HidD_GetHidGuid(&guid);
    catalyst::STATUS_CODE status = CATALYST_STATUS_CODE_SUCCESS;
    if (!SetupDiOpenDeviceInterfaceW(list, path, 0, &iface)) status = athdv_win_error(GetLastError());
    else if (catmm_compare(&iface.InterfaceClassGuid, &guid, sizeof(guid)) != 0)
        status = CATALYST_STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED;
    else if (!SetupDiGetDeviceInterfaceDetailW(list, &iface, &storage.detail, sizeof(storage), 0, &info))
        status = athdv_win_error(GetLastError());
    else {
        const WCHAR* identity = storage.detail.DevicePath;
        catalyst::NUINT units = (sizeof(storage) - ((const CATALYST_BYTE*) identity - storage.bytes)) / sizeof(WCHAR);
        status = athdv_win_utf8(identity, units, d->identity, sizeof(d->identity));
        if (status == CATALYST_STATUS_CODE_SUCCESS) {
            d->scheme = (CATALYST_ASCII) "windows-hid";
            athdv_reference_add_text(d, "windows-hid", d->identity);
            athdv_win_metadata(list, &info, d);
            HANDLE handle = CreateFileW(identity, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0);
            if (handle == INVALID_HANDLE_VALUE) {
                d->capability_status = athdv_win_error(GetLastError());
                athdv_capability_add(d, "hid-usage", d->capability_status, 0, 0);
            } else {
                athdv_win_hid(handle, d);
                if (!CloseHandle(handle)) status = athdv_win_error(GetLastError());
            }
        }
    }
    if (!SetupDiDestroyDeviceInfoList(list) && status == CATALYST_STATUS_CODE_SUCCESS) status = athdv_win_error(GetLastError());
    return status;
}

/* Monitor source names/handles can identify multiple cloned monitor endpoints. */
struct ATHDVLIB_WIN_SCAN {
    ATHDVLIB_DEVICES* devices;
    ATHDVLIB_DEVICE* device;
    const WCHAR* name;
    HMONITOR handle;
    bool interface_path;
    bool matched;
    catalyst::STATUS_CODE status;
};

static catalyst::STATUS_CODE athdv_win_display_entry(ATHDVLIB_WIN_SCAN* scan, HMONITOR handle, const WCHAR* source,
    const WCHAR* identity, catalyst::NUINT units, const DISPLAY_DEVICEW* monitor) {
    const char* scheme = monitor ? "windows-monitor" : "windows-display-name";
    if (scan->devices) {
        ATHDVLIB_NATIVE_TEXT text;
        athdv_win_string(identity, units, &text);
        return text.status == CATALYST_STATUS_CODE_SUCCESS ?
            athdv_discovery_add(scan->devices, scheme, text.value, athdv_extent(text.value) + 1) : text.status;
    }
    if (scan->interface_path && (!monitor || CompareStringOrdinal(identity, -1, scan->name, -1, TRUE) != CSTR_EQUAL))
        return CATALYST_STATUS_CODE_SUCCESS;
    if (scan->matched) return CATALYST_STATUS_CODE_ERROR_INVALID_STATE;
    scan->matched = true;
    ATHDVLIB_DEVICE* d = scan->device;
    catalyst::STATUS_CODE status = athdv_win_utf8(identity, units, d->identity, sizeof(d->identity));
    if (status != CATALYST_STATUS_CODE_SUCCESS) return status;
    d->scheme = (CATALYST_ASCII) (monitor ? "windows-monitor" : "windows-display-source");
    athdv_display_init(&d->display);
    d->display.handle = (catalyst::NUINT) handle;
    d->display.handle_status = CATALYST_STATUS_CODE_SUCCESS;
    d->capability_status = CATALYST_STATUS_CODE_SUCCESS;
    d->output = CATALYST_TRUE;
    athdv_reference_add_text(d, scheme, d->identity);
    athdv_reference_add(d, "windows-hmonitor", &d->display.handle, sizeof(d->display.handle));
    if (monitor) {
        athdv_win_string(source, 32, &d->source);
        if (d->source.status == CATALYST_STATUS_CODE_SUCCESS)
            athdv_reference_add_text(d, "windows-display-name", d->source.value);
        athdv_win_monitor_metadata(identity, d);
        if (d->descriptor.status == CATALYST_STATUS_CODE_ERROR_NOT_FOUND)
            athdv_win_string(monitor->DeviceString, sizeof(monitor->DeviceString) / sizeof(WCHAR), &d->descriptor);
    }
    return CATALYST_STATUS_CODE_SUCCESS;
}

static BOOL CALLBACK athdv_win_monitor(HMONITOR handle, HDC, LPRECT, LPARAM context) {
    ATHDVLIB_WIN_SCAN* scan = (ATHDVLIB_WIN_SCAN*) context;
    if (scan->handle && handle != scan->handle) return TRUE;
    MONITORINFOEXW info;
    catmm_fill(&info, 0, sizeof(info)); info.cbSize = sizeof(info);
    if (!GetMonitorInfoW(handle, (LPMONITORINFO) &info)) {
        scan->status = athdv_win_error(GetLastError()); return FALSE;
    }
    if (scan->name && !scan->interface_path && CompareStringOrdinal(info.szDevice, -1, scan->name, -1, TRUE) != CSTR_EQUAL)
        return TRUE;
    bool found = false;
    for (DWORD index = 0; ; ++index) {
        DISPLAY_DEVICEW monitor;
        catmm_fill(&monitor, 0, sizeof(monitor)); monitor.cb = sizeof(monitor);
        if (!EnumDisplayDevicesW(info.szDevice, index, &monitor, EDD_GET_DEVICE_INTERFACE_NAME)) break;
        if (!(monitor.StateFlags & DISPLAY_DEVICE_ACTIVE) || !monitor.DeviceID[0]) continue;
        found = true;
        scan->status = athdv_win_display_entry(scan, handle, info.szDevice, monitor.DeviceID,
            sizeof(monitor.DeviceID) / sizeof(WCHAR), &monitor);
        if (scan->status != CATALYST_STATUS_CODE_SUCCESS) return FALSE;
    }
    if (!found) scan->status = athdv_win_display_entry(scan, handle, info.szDevice, info.szDevice,
        sizeof(info.szDevice) / sizeof(WCHAR), 0);
    return scan->status == CATALYST_STATUS_CODE_SUCCESS ? TRUE : FALSE;
}

static catalyst::STATUS_CODE athdv_win_displays(ATHDVLIB_WIN_SCAN* scan) {
    if (!EnumDisplayMonitors(0, 0, athdv_win_monitor, (LPARAM) scan) && scan->status == CATALYST_STATUS_CODE_SUCCESS)
        return CATALYST_STATUS_CODE_ERROR_IO_ERROR;
    return scan->status;
}

catalyst::STATUS_CODE athdv_native_discover(ATHDVLIB_DEVICES* devices) {
    catalyst::STATUS_CODE status = athdv_win_scan_hid(devices);
    if (status != CATALYST_STATUS_CODE_SUCCESS) return status;
    ATHDVLIB_WIN_SCAN scan = { devices, 0, 0, 0, false, false, CATALYST_STATUS_CODE_SUCCESS };
    return athdv_win_displays(&scan);
}

catalyst::STATUS_CODE athdv_native_resolve(const ATHDVLIB_REFERENCE* ref, ATHDVLIB_DEVICE* d) {
    if (athdv_scheme(ref->scheme, "windows-hid")) {
        WCHAR path[1024];
        catalyst::STATUS_CODE status = athdv_win_reference_text(ref, path, 1024);
        return status == CATALYST_STATUS_CODE_SUCCESS ? athdv_win_resolve_hid(path, d) : status;
    }
    if (athdv_scheme(ref->scheme, "windows-raw-input")) {
        catalyst::NUINT value;
        if (ref->size != sizeof(value) || !ref->data) return CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT;
        catmm_copy(&value, ref->data, sizeof(value));
        if (!value) return CATALYST_STATUS_CODE_ERROR_NOT_FOUND;
        WCHAR path[1024]; catmm_fill(path, 0, sizeof(path));
        UINT size = sizeof(path) / sizeof(WCHAR);
        UINT got = GetRawInputDeviceInfoW((HANDLE) value, RIDI_DEVICENAME, path, &size);
        if (got == (UINT) -1) return athdv_win_error(GetLastError());
        if (!got || got >= sizeof(path) / sizeof(WCHAR)) return CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT;
        catalyst::STATUS_CODE status = athdv_win_resolve_hid(path, d);
        if (status == CATALYST_STATUS_CODE_SUCCESS) {
            d->raw_input = value;
            athdv_reference_add(d, "windows-raw-input", &d->raw_input, sizeof(d->raw_input));
        }
        return status;
    }
    ATHDVLIB_WIN_SCAN scan = { 0, d, 0, 0, false, false, CATALYST_STATUS_CODE_SUCCESS };
    WCHAR name[1024];
    if (athdv_scheme(ref->scheme, "windows-hmonitor")) {
        catalyst::NUINT value;
        if (ref->size != sizeof(value) || !ref->data) return CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT;
        catmm_copy(&value, ref->data, sizeof(value));
        if (!value) return CATALYST_STATUS_CODE_ERROR_NOT_FOUND;
        scan.handle = (HMONITOR) value;
        athdv_win_monitor(scan.handle, 0, 0, (LPARAM) &scan);
    } else if (athdv_scheme(ref->scheme, "windows-monitor") || athdv_scheme(ref->scheme, "windows-display-name")) {
        catalyst::STATUS_CODE status = athdv_win_reference_text(ref, name, 1024);
        if (status != CATALYST_STATUS_CODE_SUCCESS) return status;
        scan.name = name; scan.interface_path = athdv_scheme(ref->scheme, "windows-monitor") != CATALYST_FALSE;
        scan.status = athdv_win_displays(&scan);
    } else return CATALYST_STATUS_CODE_ERROR_NOT_IMPLEMENTED;
    if (scan.status != CATALYST_STATUS_CODE_SUCCESS) return scan.status;
    return scan.matched ? CATALYST_STATUS_CODE_SUCCESS : CATALYST_STATUS_CODE_ERROR_NOT_FOUND;
}
