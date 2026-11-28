#include "device_test.hpp"
#if TARGET_PLATFORM_DARWIN
#include <CoreGraphics/CoreGraphics.h>
#elif TARGET_PLATFORM_WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#elif TARGET_PLATFORM_LINUX
#include <dirent.h>
#endif
#undef TRUE
#undef FALSE

static bool same_reference(const ATHDVLIB_REFERENCE& a, const ATHDVLIB_REFERENCE& b) {
    return a.scheme && b.scheme && a.data && b.data && a.size && a.size == b.size &&
        std::strcmp((const char*) a.scheme, (const char*) b.scheme) == 0 &&
        std::memcmp(a.data, b.data, a.size) == 0;
}

static void check_device(TestReport& report, const ATHDVLIB_DEVICE* d) {
    ATHDVLIB_IDENTIFIER id, other;
    athdv_device_get_identifier(d, &id);
    catalyst::device::device_get_identifier(d, &other);
    report.check(same_identifier(id, other), "instance identifier / C++ parity");
    ATHDVLIB_METADATA m, n;
    athdv_device_get_metadata(d, &m); catalyst::device::device_get_metadata(d, &n);
    const ATHDVLIB_TEXT* fields[] = {&m.serial, &m.manufacturer, &m.product, &m.descriptor, &m.revision};
    const ATHDVLIB_TEXT* cpp[] = {&n.serial, &n.manufacturer, &n.product, &n.descriptor, &n.revision};
    for (catalyst::BYTE k = 0; k < 5; ++k) {
        report.check(fields[k]->status == cpp[k]->status && fields[k]->value == cpp[k]->value, "metadata parity");
        report.check(fields[k]->status == catalyst::STATUS_CODE_SUCCESS ?
            fields[k]->value && *fields[k]->value : !fields[k]->value, "metadata availability");
    }
    report.check(m.hwid_status == n.hwid_status && m.hwid_count == n.hwid_count, "HWID count parity");
    report.check(m.hwid_status == catalyst::STATUS_CODE_SUCCESS || !m.hwid_count, "HWID failure extent");
    for (catalyst::NUINT k = 0; k < m.hwid_count; ++k) {
        ATHDVLIB_IDENTIFIER a, b;
        athdv_device_get_hwid(d, k, &a); catalyst::device::device_get_hwid(d, k, &b);
        report.check(same_identifier(a, b), "HWID parity");
    }
    const ATHDVLIB_CAPABILITY *caps = 0, *cppCaps = 0;
    catalyst::NUINT count = 0, cppCount = 0;
    athdv_device_get_capabilities(d, &caps, &count);
    catalyst::device::device_get_capabilities(d, &cppCaps, &cppCount);
    report.check(caps && count >= 2 && caps == cppCaps && count == cppCount, "capability collection parity");
    for (catalyst::NUINT k = 0; k < count; ++k) {
        ATHDVLIB_CAPABILITY a, b;
        catalyst::RESULT r = athdv_device_get_capability(d, caps[k].scheme, &a);
        catalyst::RESULT c = catalyst::device::device_get_capability(d, caps[k].scheme, &b);
        report.check(same_result(r, c) && r.context == 0x06 && r.operation != 0 && r.detail == 0 &&
            r.status == caps[k].status && a.scheme == caps[k].scheme && a.status == b.status &&
            a.data == b.data && a.size == b.size && a.data == caps[k].data && a.size == caps[k].size,
            "named capability / C++ parity");
        report.check(a.status == catalyst::STATUS_CODE_SUCCESS ?
            ((a.size != 0) == (a.data != 0)) : (!a.data && !a.size), "capability extent");
        if (report.verbose) std::printf("      %s: status %02X, %lu bytes\n", (const char*) a.scheme, (unsigned) a.status, (unsigned long) a.size);
    }
    ATHDVLIB_CAPABILITY missing;
    catalyst::RESULT r = athdv_device_get_capability(d, (CATALYST_ASCII) "test-unknown", &missing);
    report.check(r.status == catalyst::STATUS_CODE_ERROR_NOT_FOUND && r.context == 0x06 && !missing.scheme && !missing.data && !missing.size, "missing capability");
    ATHDVLIB_REFERENCE absent;
    r = athdv_device_get_reference(d, (CATALYST_ASCII) "test-unknown", &absent);
    report.check(r.status == catalyst::STATUS_CODE_ERROR_NOT_FOUND && r.context == 0x05 && !absent.scheme && !absent.data && !absent.size, "missing reference");
}

static void check_direct(TestReport& report, const ATHDVLIB_REFERENCE& ref, bool exact) {
    ATHDVLIB_DEVICE* d = 0;
    catalyst::RESULT r = catalyst::device::device_resolve(&ref, &d);
    if (r.status == catalyst::STATUS_CODE_ERROR_INVALID_STATE) report.skip("ambiguous native reference");
    else if (report.result("direct native reference", r, 0x03)) {
        ATHDVLIB_REFERENCE alias;
        report.check(athdv_device_get_reference(d, ref.scheme, &alias).status == catalyst::STATUS_CODE_SUCCESS &&
            (!exact || same_reference(ref, alias)), "direct native reference round trip");
        check_device(report, d);
        report.result("free direct device", athdv_device_free(d), 0x04);
    } else report.check(!d, "direct resolve failure ownership");
}

int main(int argc, char** argv) {
    TestReport report(take_verbose(&argc, &argv));
    if (argc != 1) return 1;
    std::printf("ATHDVLIB Tests\nTarget: %s/%s/%s\n", TARGET_VENDOR, TARGET_SYSTEM, TARGET_ARCHITECTURE);
    // Import a reference independently of Aether discovery.
#if TARGET_PLATFORM_DARWIN || TARGET_PLATFORM_WIN32
#if TARGET_PLATFORM_DARWIN
    CATALYST_UINT native = (CATALYST_UINT) CGMainDisplayID();
    const char* scheme = "darwin-display";
#else
    POINT point = {0, 0};
    CATALYST_NUINT native = (CATALYST_NUINT) MonitorFromPoint(point, MONITOR_DEFAULTTOPRIMARY);
    const char* scheme = "windows-hmonitor";
#endif
    if (native) {
        ATHDVLIB_REFERENCE ref = {(CATALYST_ASCII) scheme, &native, sizeof(native)};
        check_direct(report, ref, true);
#if TARGET_PLATFORM_WIN32
        MONITORINFOEXW info; std::memset(&info, 0, sizeof(info)); info.cbSize = sizeof(info);
        if (GetMonitorInfoW((HMONITOR) native, (LPMONITORINFO) &info)) {
            char name[128];
            int length = WideCharToMultiByte(CP_UTF8, 0, info.szDevice, -1, name, sizeof(name), 0, 0);
            if (length > 0) {
                ATHDVLIB_REFERENCE source = {(CATALYST_ASCII) "windows-display-name", name, (CATALYST_NUINT) length};
                check_direct(report, source, true);
            } else report.check(false, "native display name conversion");
        } else report.check(false, "native display name acquisition");
#endif
    } else report.skip("no native primary display");
    ATHDVLIB_REFERENCE malformed = {(CATALYST_ASCII) scheme, &native, 1};
#elif TARGET_PLATFORM_LINUX
    DIR* dir = opendir("/sys/class/input");
    bool direct = false;
    if (dir) {
        struct dirent* entry;
        while ((entry = readdir(dir)) != 0) {
            if (std::strncmp(entry->d_name, "event", 5) != 0) continue;
            char path[512] = "/sys/class/input/";
            if (std::strlen(entry->d_name) >= sizeof(path) - std::strlen(path)) continue;
            std::strcat(path, entry->d_name);
            ATHDVLIB_REFERENCE ref = {(CATALYST_ASCII) "linux-sysfs", path, (CATALYST_NUINT) (std::strlen(path) + 1)};
            check_direct(report, ref, false);
            direct = true; break;
        }
        closedir(dir);
    }
    if (!direct) report.skip("no independent evdev endpoint");
    const char invalidText[] = "unterminated";
    ATHDVLIB_REFERENCE malformed = {(CATALYST_ASCII) "linux-sysfs", invalidText, sizeof(invalidText) - 1};
#else
    ATHDVLIB_REFERENCE malformed = {(CATALYST_ASCII) "test-unknown", 0, 0};
#endif
    ATHDVLIB_DEVICE* failed = 0;
#if TARGET_PLATFORM_DARWIN || TARGET_PLATFORM_WIN32 || TARGET_PLATFORM_LINUX
    catalyst::RESULT bad = athdv_device_resolve(&malformed, &failed);
    report.check(bad.status == catalyst::STATUS_CODE_ERROR_MALFORMED_INPUT && bad.context == 0x03 && !failed, "malformed native reference");
#endif
    ATHDVLIB_REFERENCE unknown = {(CATALYST_ASCII) "test-unknown", 0, 0};
    catalyst::RESULT invalid = athdv_device_resolve(&unknown, &failed);
    report.check(invalid.status == catalyst::STATUS_CODE_ERROR_NOT_IMPLEMENTED && invalid.context == 0x03 && !failed, "unknown reference scheme");
    ATHDVLIB_DEVICES* list = test_snapshot(&report);
    if (!list) return report.finish();
    catalyst::NUINT count = athdv_devices_get_count(list);
    report.check(count == catalyst::device::devices_get_count(list), "discovery count parity");
    std::printf("Devices: %lu\n", (unsigned long) count);
    ATHDVLIB_DEVICE* retained = 0;
    if (!count) report.skip("no devices discovered");
    for (catalyst::NUINT j = 0; j < count; ++j) {
        ATHDVLIB_REFERENCE a, b;
        athdv_devices_get(list, j, &a); catalyst::device::devices_get(list, j, &b);
        report.check(same_reference(a, b), "discovered native reference parity");
        const char* scheme = (const char*) a.scheme;
#if TARGET_PLATFORM_WIN32
        report.check(!std::strcmp(scheme, "windows-hid") || !std::strcmp(scheme, "windows-monitor") ||
            !std::strcmp(scheme, "windows-display-name"), "interaction endpoint scope");
#elif TARGET_PLATFORM_DARWIN
        report.check(!std::strcmp(scheme, "darwin-hid") || !std::strcmp(scheme, "darwin-display"), "interaction endpoint scope");
#elif TARGET_PLATFORM_LINUX
        report.check(!std::strcmp(scheme, "linux-sysfs"), "interaction endpoint scope");
#endif
        ATHDVLIB_DEVICE* d = 0;
        catalyst::RESULT r = athdv_device_resolve(&a, &d);
        if (r.status == catalyst::STATUS_CODE_ERROR_INVALID_STATE) { report.skip("ambiguous native reference"); continue; }
        if (!report.result("resolve discovered reference", r, 0x03)) { report.check(!d, "resolve failure ownership"); continue; }
        print_device(j, d);
        check_device(report, d);
        ATHDVLIB_REFERENCE own, cpp;
        catalyst::RESULT ar = athdv_device_get_reference(d, a.scheme, &own);
        catalyst::RESULT cr = catalyst::device::device_get_reference(d, a.scheme, &cpp);
        report.check(same_result(ar, cr) && ar.status == catalyst::STATUS_CODE_SUCCESS &&
            same_reference(own, cpp) && same_reference(a, own), "native reference round trip");
        if (!retained) retained = d;
        else report.result("free device", athdv_device_free(d), 0x04);
    }
    report.result("free discovery", athdv_devices_free(list), 0x02);
    if (retained) {
        check_device(report, retained);
        report.result("free independently retained device", catalyst::device::device_free(retained), 0x04);
    }
    return report.finish();
}
