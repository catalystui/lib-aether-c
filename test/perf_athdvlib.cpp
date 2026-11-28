#include "device_native.hpp"

static PerfOutcome discovery(void*, bool cpp) {
    ATHDVLIB_DEVICES* list = 0;
    catalyst::RESULT r = cpp ? catalyst::device::devices_enumerate(&list) : athdv_devices_enumerate(&list);
    if (r.status != catalyst::STATUS_CODE_SUCCESS) return PerfOutcome(r, 0);
    catalyst::BYTE digest = (catalyst::BYTE) athdv_devices_get_count(list);
    catalyst::RESULT released = cpp ? catalyst::device::devices_free(list) : athdv_devices_free(list);
    return PerfOutcome(released.status == catalyst::STATUS_CODE_SUCCESS ? r : released, digest);
}

static PerfOutcome resolve(void* fixture, bool cpp) {
    const ATHDVLIB_REFERENCE* ref = (const ATHDVLIB_REFERENCE*) fixture;
    ATHDVLIB_DEVICE* d = 0;
    catalyst::RESULT r = cpp ? catalyst::device::device_resolve(ref, &d) : athdv_device_resolve(ref, &d);
    if (r.status != catalyst::STATUS_CODE_SUCCESS) return PerfOutcome(r, 0);
    ATHDVLIB_IDENTIFIER id;
    athdv_device_get_identifier(d, &id);
    catalyst::BYTE digest = *id.value;
    catalyst::RESULT released = cpp ? catalyst::device::device_free(d) : athdv_device_free(d);
    return PerfOutcome(released.status == catalyst::STATUS_CODE_SUCCESS ? r : released, digest);
}

static PerfOutcome capability(void* fixture, bool cpp) {
    const ATHDVLIB_DEVICE* d = (const ATHDVLIB_DEVICE*) fixture;
    ATHDVLIB_CAPABILITY cap;
    catalyst::RESULT r = cpp ? catalyst::device::device_get_capability(d, (CATALYST_ASCII) "input", &cap) :
        athdv_device_get_capability(d, (CATALYST_ASCII) "input", &cap);
    return PerfOutcome(r, cap.data ? *(const CATALYST_BYTE*) cap.data : 0);
}

int main() {
    std::printf("ATHDVLIB Performance (Release recommended)\nTarget: %s/%s/%s\n", TARGET_VENDOR, TARGET_SYSTEM, TARGET_ARCHITECTURE);
    std::printf("Discovery and individual resolution include allocation and release. Cached capability lookup is measured separately.\n");
    int failed = 0, unavailable = 0;
    perf_record(benchmark_io("discover / free", discovery, 0, 0x01, 4096, false), &failed, &unavailable);
#if TARGET_PLATFORM_DARWIN
    benchmark_native_discovery();
#endif
    ATHDVLIB_DEVICES* list = 0;
    if (athdv_devices_enumerate(&list).status == catalyst::STATUS_CODE_SUCCESS) {
        catalyst::NUINT count = athdv_devices_get_count(list);
        if (count) {
            ATHDVLIB_REFERENCE ref;
            athdv_devices_get(list, 0, &ref);
            perf_record(benchmark_io("resolve / free", resolve, &ref, 0x03, 4096, false), &failed, &unavailable);
            ATHDVLIB_DEVICE* d = 0;
            if (athdv_device_resolve(&ref, &d).status == catalyst::STATUS_CODE_SUCCESS) {
                perf_record(benchmark_io("named capability lookup", capability, d, 0x06, 16777216UL), &failed, &unavailable);
                if (athdv_device_free(d).status != catalyst::STATUS_CODE_SUCCESS) ++failed;
            } else ++unavailable;
        } else ++unavailable;
        if (athdv_devices_free(list).status != catalyst::STATUS_CODE_SUCCESS) ++failed;
    } else ++unavailable;
    std::printf("\nFailures: %d; unavailable benchmarks: %d\n", failed, unavailable);
    return failed ? 1 : unavailable ? 2 : 0;
}
