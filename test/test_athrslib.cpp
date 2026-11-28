#include "athrslib.hpp"
#include "device_test.hpp"

int main() {
    TestReport report;
    catalyst::NUINT count = 0, cpp_count = 0, page = 0, cpp_page = 0;
    catalyst::RESULT r = athrs_system_get_processor_count(&count);
    catalyst::RESULT c = catalyst::resource::system_get_processor_count(&cpp_count);
    if (report.result("online logical processors", r, 0x01)) {
        report.check(count != 0, "positive processor count");
        std::printf("Online logical processors: %lu\n", (unsigned long) count);
    } else report.check(!count, "processor failure output");
    if (report.result("C++ online logical processors", c, 0x01))
        report.check(cpp_count != 0, "positive C++ processor count");
    else report.check(!cpp_count, "C++ processor failure output");
    r = athrs_system_get_page_size(&page);
    c = catalyst::resource::system_get_page_size(&cpp_page);
    if (report.result("base page size", r, 0x02)) {
        report.check(page != 0 && page == cpp_page && same_result(r, c), "page size / C++ parity");
        std::printf("Base page bytes: %lu\n", (unsigned long) page);
    } else report.check(!page, "page failure output");
#if CATALYST_SUPPORTS_64BIT
    catalyst::ULONG memory = 0, cpp_memory = 0;
    r = athrs_system_get_physical_memory(&memory);
    c = catalyst::resource::system_get_physical_memory(&cpp_memory);
    if (report.result("physical memory", r, 0x03))
        report.check(memory != 0, "positive physical memory");
    else report.check(!memory, "memory failure output");
    if (report.result("C++ physical memory", c, 0x03))
        report.check(cpp_memory != 0, "positive C++ physical memory");
    else report.check(!cpp_memory, "C++ memory failure output");
#endif
    return report.finish();
}
