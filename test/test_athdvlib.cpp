#include "display_fixture.hpp"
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
int main(int argc, char** argv) {
    const char* path = 0;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--verbose")) verbose = true;
        else path = argv[i];
    }
    std::printf("ATHDVLIB Tests\nTarget: %s/%s/%s\n", TARGET_VENDOR, TARGET_SYSTEM, TARGET_ARCHITECTURE);
    CATALYST_BYTE guard[8];
    std::memset(guard, 0xA5, sizeof(guard));
    CATALYST_BYTE malformed = 1;
    CATALYST_NUINT required = 7;
    CATALYST_RESULT r = athdv_display_get_edid(&malformed, 0, guard, sizeof(guard), &required);
#if TARGET_PLATFORM_WIN32 || TARGET_PLATFORM_DARWIN || TARGET_PLATFORM_LINUX
    check(matches(r, CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT, 0x10) && required == 0 &&
        unchanged(guard, sizeof(guard)), "malformed native representation preserves output");
#else
    check(matches(r, CATALYST_STATUS_CODE_ERROR_NOT_IMPLEMENTED, 1) && required == 0 &&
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
