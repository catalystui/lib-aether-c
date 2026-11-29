#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "athidlib.hpp"


typedef CATALYST_RESULT (*Query)(catalyst::UTF8W, catalyst::NUINT, catalyst::NUINT*);
typedef catalyst::RESULT (*QueryCpp)(catalyst::UTF8W, catalyst::NUINT, catalyst::NUINT*);

struct TestCase {
    const char* name;
    catalyst::CONTEXT_CODE context;
    Query query;
    QueryCpp cpp;
};

static const TestCase cases[] = {
    { "athid_system_get_name", 0x01, athid_system_get_name, catalyst::system_get_name },
    { "athid_system_get_version", 0x02, athid_system_get_version, catalyst::system_get_version },
    { "athid_system_get_distribution", 0x03, athid_system_get_distribution, catalyst::system_get_distribution },
    { "athid_system_get_distribution_version", 0x04, athid_system_get_distribution_version, catalyst::system_get_distribution_version },
    { "athid_system_get_hostname", 0x05, athid_system_get_hostname, catalyst::system_get_hostname }
};

#if TARGET_PLATFORM_WIN32
static const catalyst::OPERATION_CODE sizeOperation = 0x41;
static const catalyst::OPERATION_CODE copyOperation = 0x42;
static const catalyst::OPERATION_CODE overflowOperation = 0x43;
#else
static const catalyst::OPERATION_CODE sizeOperation = 0x01;
static const catalyst::OPERATION_CODE copyOperation = 0x02;
static const catalyst::OPERATION_CODE overflowOperation = 0x03;
#endif

static catalyst::BOOL matches(catalyst::RESULT result, catalyst::STATUS_CODE status, catalyst::CONTEXT_CODE context, catalyst::OPERATION_CODE operation) {
    return result.status == status && result.context == context &&
        result.operation == operation && result.detail == 0 ? catalyst::TRUE : catalyst::FALSE;
}

static int test_query(const TestCase& test, int* unavailable) {
    catalyst::NUINT required = 0;
    catalyst::RESULT result = test.query(0, 0, &required);
    if (!catalyst::status_code_is_success(result.status)) {
        catalyst::BOOL expected = result.status == catalyst::STATUS_CODE_ERROR_NOT_FOUND ||
            result.status == catalyst::STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED ||
            result.status == catalyst::STATUS_CODE_ERROR_ACCESS_DENIED ||
            result.status == catalyst::STATUS_CODE_ERROR_NOT_IMPLEMENTED;
        if (expected && result.context == test.context && result.operation != 0 &&
            result.detail == 0 && required == 0) {
            std::printf("SKIP: %s unavailable (status %02X, operation %02X)\n",
                test.name, (unsigned int) result.status, (unsigned int) result.operation);
            ++*unavailable;
            return 0;
        }
        std::printf("FAIL: %s size query (%02X %02X %02X %02X)\n", test.name,
            (unsigned int) result.status, (unsigned int) result.context,
            (unsigned int) result.operation, (unsigned int) result.detail);
        return 1;
    }
    if (!matches(result, catalyst::STATUS_CODE_SUCCESS, test.context, sizeOperation) || required < 2) {
        std::printf("FAIL: %s size query contract\n", test.name);
        return 1;
    }
    if (required == CATALYST_NUINT_MAX) {
        std::printf("SKIP: %s cannot fit a guard byte\n", test.name);
        ++*unavailable;
        return 0;
    }
    catalyst::NUINT extent = (catalyst::NUINT) (required + (catalyst::NUINT) 1);
    catalyst::UTF8W output = (catalyst::UTF8W) std::malloc((size_t) extent);
    catalyst::UTF8W cppOutput = (catalyst::UTF8W) std::malloc((size_t) extent);
    if (output == 0 || cppOutput == 0) {
        std::free(output);
        std::free(cppOutput);
        std::printf("FAIL: %s fixture allocation\n", test.name);
        return 1;
    }
    int failed = 0;
    catalyst::NUINT actual = 0;
    std::memset(output, 0xA5, (size_t) extent);
    result = test.query(output, required, &actual);
    if (!matches(result, catalyst::STATUS_CODE_SUCCESS, test.context, copyOperation) ||
        actual != required || output[required - (catalyst::NUINT) 1] != 0 ||
        output[required] != 0xA5 || std::memchr(output, 0, (size_t) required - 1) != 0) {
        std::printf("FAIL: %s exact capacity / terminator / guard\n", test.name);
        ++failed;
    } else {
        std::printf("PASS: %s = %s\n", test.name, (const char*) output);
    }

    catalyst::NUINT cppRequired = 0;
    std::memset(cppOutput, 0xA5, (size_t) extent);
    catalyst::RESULT cppResult = test.cpp(0, 0, &cppRequired);
    if (!matches(cppResult, catalyst::STATUS_CODE_SUCCESS, test.context, sizeOperation) || cppRequired != required) {
        std::printf("FAIL: %s C++ size query\n", test.name);
        ++failed;
    }
    cppResult = test.cpp(cppOutput, extent, &cppRequired);
    if (!matches(cppResult, catalyst::STATUS_CODE_SUCCESS, test.context, copyOperation) ||
        cppRequired != required || cppOutput[required - (catalyst::NUINT) 1] != 0 ||
        cppOutput[required] != 0xA5 || failed != 0 ||
        std::memcmp(output, cppOutput, (size_t) required) != 0) {
        std::printf("FAIL: %s C++ output / oversized buffer\n", test.name);
        ++failed;
    }

    // Zero capacity and a short writable extent are both valid invocations.
    for (catalyst::BYTE trial = 0; trial < 2; ++trial) {
        catalyst::NUINT capacity = trial == 0 ? (catalyst::NUINT) 0 : (catalyst::NUINT) (required - (catalyst::NUINT) 1);
        std::memset(output, 0xA5, (size_t) extent);
        actual = 0;
        result = test.query(output, capacity, &actual);
        catalyst::BOOL passed = matches(result, catalyst::STATUS_CODE_ERROR_BUFFER_OVERFLOW, test.context, overflowOperation) &&
            actual == required ? catalyst::TRUE : catalyst::FALSE;
        for (catalyst::NUINT i = 0; i < extent; ++i) {
            if (output[i] != 0xA5) passed = catalyst::FALSE;
        }
        if (!passed) {
            std::printf("FAIL: %s short-buffer preservation (%lu units)\n", test.name, (unsigned long) capacity);
            ++failed;
        } else {
            std::printf("PASS: %s short-buffer preservation (%lu units)\n", test.name, (unsigned long) capacity);
        }
    }
    std::free(output);
    std::free(cppOutput);
    return failed;
}

int main() {
    std::printf("ATHIDLIB Tests\n");
    std::printf("Target: %s/%s/%s\n", TARGET_VENDOR, TARGET_SYSTEM, TARGET_ARCHITECTURE);
    int failed = 0;
    int unavailable = 0;
    ATHIDLIB_SYSTEM system = athid_system_get_type();
    ATHIDLIB_ARCHITECTURE arch = athid_system_get_architecture();
#if TARGET_PLATFORM_WIN32
    const ATHIDLIB_SYSTEM expected = ATHIDLIB_SYSTEM_WINDOWS;
#elif TARGET_PLATFORM_DARWIN
    const ATHIDLIB_SYSTEM expected = ATHIDLIB_SYSTEM_DARWIN;
#elif TARGET_PLATFORM_LINUX
    const ATHIDLIB_SYSTEM expected = ATHIDLIB_SYSTEM_LINUX;
#else
    const ATHIDLIB_SYSTEM expected = ATHIDLIB_SYSTEM_UNKNOWN;
#endif
    if (system != expected || system != catalyst::system_get_type()) {
        ++failed; std::printf("FAIL: system type parity / expected family\n");
    } else std::printf("PASS: system type = %02X\n", (unsigned) system);
    if (arch != catalyst::system_get_architecture() ||
        (arch > ATHIDLIB_ARCHITECTURE_ARM64 && arch != ATHIDLIB_ARCHITECTURE_UNSUPPORTED)) {
        ++failed; std::printf("FAIL: architecture parity / defined value\n");
    } else if (arch == ATHIDLIB_ARCHITECTURE_UNKNOWN || arch == ATHIDLIB_ARCHITECTURE_UNSUPPORTED) {
        ++unavailable; std::printf("SKIP: native architecture = %02X\n", (unsigned) arch);
    } else std::printf("PASS: native architecture = %02X\n", (unsigned) arch);
    ATHIDLIB_DISPLAY_SERVER display = athid_system_get_display_server();
    catalyst::BOOL displayValid = catalyst::FALSE;
#if TARGET_PLATFORM_WIN32
    displayValid = display == ATHIDLIB_DISPLAY_SERVER_WIN32;
#elif TARGET_PLATFORM_DARWIN
    displayValid = display == ATHIDLIB_DISPLAY_SERVER_QUARTZ;
#elif TARGET_PLATFORM_LINUX
    displayValid = display == ATHIDLIB_DISPLAY_SERVER_X11 ||
        display == ATHIDLIB_DISPLAY_SERVER_WAYLAND ||
        display == ATHIDLIB_DISPLAY_SERVER_HEADLESS ||
        display == ATHIDLIB_DISPLAY_SERVER_UNKNOWN ||
        display == ATHIDLIB_DISPLAY_SERVER_UNSUPPORTED;
#else
    displayValid = display == ATHIDLIB_DISPLAY_SERVER_UNKNOWN;
#endif
    if (!displayValid || display != catalyst::system_get_display_server() || sizeof(display) != 1) {
        ++failed; std::printf("FAIL: display server parity / defined value / byte representation\n");
    } else std::printf("PASS: display server = %02X\n", (unsigned) display);
    for (catalyst::BYTE i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        failed += test_query(cases[i], &unavailable);
    }
    std::printf("\nFailures: %d; unavailable queries: %d\n", failed, unavailable);
    if (failed != 0) return 1;
    std::printf("All available ATHIDLIB contracts verified.\n");
    return unavailable != 0 ? 2 : 0;
}
