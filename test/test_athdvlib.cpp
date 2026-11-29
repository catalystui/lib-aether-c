#include "athdvlib.hpp"
#include <cstdio>
#include <cstring>
#if TARGET_PLATFORM_WIN32
#include <windows.h>
#undef TRUE
#undef FALSE
#elif TARGET_PLATFORM_DARWIN
#include <CoreGraphics/CoreGraphics.h>
#undef TRUE
#undef FALSE
#elif TARGET_PLATFORM_LINUX
#include <dirent.h>
#include <limits.h>
#endif

/* Acquire a native display independently of Aether. Linux accepts an explicit
 * connector path; otherwise prefer a connector whose EDID attribute is nonempty. */
struct DisplayFixture {
#if TARGET_PLATFORM_WIN32
    HMONITOR value;
#elif TARGET_PLATFORM_DARWIN
    CGDirectDisplayID value;
#elif TARGET_PLATFORM_LINUX
    char value[PATH_MAX];
#else
    CATALYST_BYTE value;
#endif
    CATMMLIB_POINTER data;
    CATALYST_NUINT size;
    DisplayFixture() : data(0), size(0) {}
    bool init(const char* path = 0) {
        (void) path;
#if TARGET_PLATFORM_WIN32
        POINT origin = {0, 0};
        value = MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY);
        if (!value) return false;
#elif TARGET_PLATFORM_DARWIN
        value = CGMainDisplayID();
        if (!value) return false;
#elif TARGET_PLATFORM_LINUX
        if (path) {
            if (std::strlen(path) >= sizeof(value)) return false;
            std::strcpy(value, path);
        } else {
            DIR* dir = opendir("/sys/class/drm");
            if (!dir) return false;
            value[0] = 0;
            struct dirent* entry;
            while ((entry = readdir(dir)) != 0) {
                if (std::strlen(entry->d_name) + 21 >= sizeof(value)) continue;
                char candidate[PATH_MAX];
                std::strcpy(candidate, "/sys/class/drm/");
                std::strcat(candidate, entry->d_name);
                std::strcat(candidate, "/edid");
                FILE* file = std::fopen(candidate, "rb");
                if (!file) continue;
                int first = std::fgetc(file);
                std::fclose(file);
                candidate[std::strlen(candidate) - 5] = 0;
                if (!value[0] || first != EOF) std::strcpy(value, candidate);
                if (first != EOF) break;
            }
            closedir(dir);
            if (!value[0]) return false;
        }
        data = value; size = (CATALYST_NUINT) (std::strlen(value) + 1);
        return true;
#else
        return false;
#endif
        data = &value; size = sizeof(value);
        return true;
    }
};

#include <cstdlib>

static unsigned passed = 0, failed = 0, unavailable = 0;
static bool verbose = false;
static void check(bool ok, const char* name) {
    if (ok) { ++passed; if (verbose) std::printf("PASS: %s\n", name); }
    else { ++failed; std::printf("FAIL: %s\n", name); }
}
static bool matches(CATALYST_RESULT r, CATALYST_STATUS_CODE status, CATALYST_BYTE operation) {
    return r.status == status && r.context == 1 && r.operation == operation && r.detail == 0;
}
static bool unchanged(const CATALYST_BYTE* bytes, size_t n) {
    for (size_t i = 0; i < n; ++i) if (bytes[i] != 0xA5) return false;
    return true;
}

typedef void (*EdidProcedure)(CATMMLIB_POINTER, CATALYST_ASCIIW);

/* Check both wrappers against known values and protect the writable extent. */
static void check_field(const CATALYST_BYTE* edid, EdidProcedure c, EdidProcedure cpp,
    size_t capacity, const char* expected, const char* label) {
    CATALYST_BYTE a[16], b[16];
    std::memset(a, 0xA5, sizeof(a));
    std::memset(b, 0xA5, sizeof(b));
    c(edid, a + 1);
    cpp(edid, b + 1);
    size_t length = std::strlen(expected) + 1;
    bool ok = length <= capacity && std::memcmp(a + 1, expected, length) == 0 &&
        std::memcmp(b + 1, expected, length) == 0 &&
        a[0] == 0xA5 && b[0] == 0xA5 &&
        unchanged(a + 1 + capacity, sizeof(a) - 1 - capacity) &&
        unchanged(b + 1 + capacity, sizeof(b) - 1 - capacity);
    check(ok, label);
    if (!ok) {
        std::printf("  EDID bytes 8 and 9: %02X %02X; expected: %s\n", (unsigned) edid[8], (unsigned) edid[9], expected);
        std::printf("  C / C++ output bytes:");
        for (size_t i = 0; i < capacity; ++i)
            std::printf(" %02X/%02X", (unsigned) a[i + 1], (unsigned) b[i + 1]);
        std::printf("\n");
        std::printf("  Guards: %02X/%02X before; %02X/%02X after\n",
            (unsigned) a[0], (unsigned) b[0], (unsigned) a[capacity + 1], (unsigned) b[capacity + 1]);
    }
}

static void descriptor(const CATALYST_BYTE* edid, const char* expected, const char* label) {
    check_field(edid, athdv_edid_get_descriptor, catalyst::device::edid_get_descriptor, 14, expected, label);
}

static void manufacturer(const CATALYST_BYTE* edid, const char* expected, const char* label) {
    check_field(edid, athdv_edid_get_manufacturer, catalyst::device::edid_get_manufacturer, 4, expected, label);
}

static void test_edid_fields() {
    std::printf("\nEDID field extraction (synthetic base blocks)\n");
    CATALYST_BYTE edid[128];
    std::memset(edid, 0, sizeof(edid));
    descriptor(edid, "", "no descriptor");
    manufacturer(edid, "", "zero manufacturer letters");

    for (unsigned slot = 0; slot < 4; ++slot) {
        std::memset(edid, 0, sizeof(edid));
        unsigned offset = 0x36 + slot * 18;
        edid[offset + 3] = 0xFC;
        std::memcpy(edid + offset + 5, "  Catalyst  \n", 13);
        descriptor(edid, "Catalyst", "descriptor slot / space and newline trimming");
    }

    std::memset(edid, 0, sizeof(edid));
    edid[0x36 + 3] = 0xFC;
    std::memcpy(edid + 0x36 + 5, "ABCDEFGHIJKLM", 13);
    descriptor(edid, "ABCDEFGHIJKLM", "maximum thirteen-character descriptor");

    edid[0x36 + 3] = 0;
    edid[0x36 + 4] = 0xFC;
    descriptor(edid, "ABCDEFGHIJKLM", "legacy alternate descriptor tag");

    edid[0x36 + 5] = 0xFF;
    descriptor(edid, "", "non-ASCII descriptor");
    edid[0x48 + 3] = 0xFC;
    std::memcpy(edid + 0x48 + 5, "Next\n", 5);
    descriptor(edid, "Next", "skip undecodable descriptor");
    edid[0x36 + 5] = 'A';
    edid[0x36 + 6] = 0;
    descriptor(edid, "A", "first decodable descriptor / zero terminator");

    std::memset(edid, 0, sizeof(edid));
    edid[0x36 + 3] = 0xFC;
    std::memset(edid + 0x36 + 5, ' ', 13);
    descriptor(edid, "", "space-only descriptor");
    edid[0x36] = 1;
    std::memcpy(edid + 0x36 + 5, "Timing", 6);
    descriptor(edid, "", "timing block is not a descriptor");

    edid[8] = 0x10; edid[9] = 0xAC;
    manufacturer(edid, "DEL", "known EISA manufacturer ID");

    /* Exercise every five-bit value in each position, including the split field. */
    for (unsigned position = 0; position < 3; ++position) {
        for (unsigned code = 0; code < 32; ++code) {
            unsigned letters[3] = {1, 13, 26};
            letters[position] = code;
            unsigned packed = (letters[0] << 10) | (letters[1] << 5) | letters[2];
            edid[8] = (CATALYST_BYTE) (packed >> 8);
            edid[9] = (CATALYST_BYTE) packed;
            char expected[4] = {0, 0, 0, 0};
            if (code >= 1 && code <= 26) {
                for (unsigned j = 0; j < 3; ++j)
                    expected[j] = (char) (0x40 + letters[j]);
            }
            manufacturer(edid, expected, "manufacturer letter range / bit extraction");
        }
    }
    edid[8] = 0x90; edid[9] = 0xAC;
    manufacturer(edid, "DEL", "unused high bit does not affect manufacturer letters");
}

int main(int argc, char** argv) {
    const char* path = 0;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--verbose")) verbose = true;
        else path = argv[i];
    }
    std::printf("ATHDVLIB Tests\nTarget: %s/%s/%s\n", TARGET_VENDOR, TARGET_SYSTEM, TARGET_ARCHITECTURE);
    test_edid_fields();
    std::printf("\nNative EDID retrieval\n");
    CATALYST_BYTE guard[8];
    std::memset(guard, 0xA5, sizeof(guard));
    CATALYST_BYTE malformed = 1;
    CATALYST_NUINT required = 7;
    CATALYST_RESULT r = athdv_display_get_edid(&malformed, 0, guard, sizeof(guard), &required);
#if TARGET_PLATFORM_WIN32 || TARGET_PLATFORM_DARWIN || TARGET_PLATFORM_LINUX
#if TARGET_PLATFORM_WIN32
    const CATALYST_BYTE malformed_operation = 0x30;
#elif TARGET_PLATFORM_DARWIN
    const CATALYST_BYTE malformed_operation = 0x50;
#else
    const CATALYST_BYTE malformed_operation = 0x10;
#endif
    check(matches(r, CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT, malformed_operation) && required == 0 &&
        unchanged(guard, sizeof(guard)), "malformed native representation preserves output");
#else
    check(matches(r, CATALYST_STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x70) && required == 0 &&
        unchanged(guard, sizeof(guard)), "unimplemented target preserves output");
#endif
    DisplayFixture display;
    if (!display.init(path)) {
        ++unavailable; std::printf("SKIP: no native display reference\n");
    } else {
        r = athdv_display_get_edid(display.data, display.size, 0, 0, &required);
        if (r.status == CATALYST_STATUS_CODE_ERROR_NOT_FOUND || r.status == CATALYST_STATUS_CODE_ERROR_ACCESS_DENIED ||
            r.status == CATALYST_STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED || r.status == CATALYST_STATUS_CODE_ERROR_INVALID_STATE ||
            r.status == CATALYST_STATUS_CODE_ERROR_NOT_IMPLEMENTED) {
            check(r.context == 1 && r.operation != 0 && required == 0, "unavailable size query contract");
            CATALYST_NUINT actual = 7;
            CATALYST_RESULT copy = catalyst::device::display_get_edid(display.data, display.size, guard, sizeof(guard), &actual);
            check(copy.status == r.status && copy.context == r.context && copy.operation == r.operation &&
                copy.detail == r.detail && actual == 0 && unchanged(guard, sizeof(guard)), "unavailable C++ output preservation");
            ++unavailable;
            std::printf("SKIP: EDID unavailable (%02X %02X %02X %02X)\n", (unsigned) r.status, (unsigned) r.context, (unsigned) r.operation, (unsigned) r.detail);
        } else if (!matches(r, CATALYST_STATUS_CODE_SUCCESS, 2) || !required || required == CATALYST_NUINT_MAX) {
            check(false, "EDID size query");
        } else {
            size_t extent = (size_t) required + 1;
            CATALYST_BYTE* bytes = (CATALYST_BYTE*) std::malloc(extent);
            CATALYST_BYTE* cpp = (CATALYST_BYTE*) std::malloc(extent);
            if (!bytes || !cpp) check(false, "fixture allocation");
            else {
                CATALYST_NUINT actual = 0;
                std::memset(bytes, 0xA5, extent);
                r = athdv_display_get_edid(display.data, display.size, bytes, required, &actual);
                check(matches(r, CATALYST_STATUS_CODE_SUCCESS, 4) && actual == required && bytes[required] == 0xA5, "exact capacity / guard");
                std::memset(cpp, 0xA5, extent);
                r = catalyst::device::display_get_edid(display.data, display.size, cpp, (CATALYST_NUINT) extent, &actual);
                check(matches(r, CATALYST_STATUS_CODE_SUCCESS, 4) && actual == required && cpp[required] == 0xA5 &&
                    std::memcmp(bytes, cpp, required) == 0, "C++ parity / oversized buffer");
                for (unsigned i = 0; i < 2; ++i) {
                    std::memset(cpp, 0xA5, extent);
                    r = athdv_display_get_edid(display.data, display.size, cpp, i ? required - 1 : 0, &actual);
                    check(matches(r, CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW, 3) && actual == required &&
                        unchanged(cpp, extent), "short buffer preservation");
                }
                std::printf("EDID: %lu bytes\n", (unsigned long) required);
            }
            std::free(bytes); std::free(cpp);
        }
    }
    std::printf("\nPassed: %u; failures: %u; unavailable: %u\n", passed, failed, unavailable);
    return failed ? 1 : unavailable ? 2 : 0;
}
