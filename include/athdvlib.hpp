#ifndef ATHDVLIB_HPP
#define ATHDVLIB_HPP
#include "catalyst.hpp"
#include "athdvlib.h"

namespace catalyst {
namespace device {

inline RESULT devices_enumerate(ATHDVLIB_DEVICES** devices) {
    return ::athdv_devices_enumerate(devices);
}

inline RESULT devices_free(ATHDVLIB_DEVICES* devices) {
    return ::athdv_devices_free(devices);
}

inline NUINT devices_get_count(const ATHDVLIB_DEVICES* devices) {
    return ::athdv_devices_get_count(devices);
}

inline void devices_get(const ATHDVLIB_DEVICES* devices, NUINT index, ATHDVLIB_REFERENCE* reference) {
    ::athdv_devices_get(devices, index, reference);
}

inline RESULT device_resolve(const ATHDVLIB_REFERENCE* reference, ATHDVLIB_DEVICE** device) {
    return ::athdv_device_resolve(reference, device);
}

inline RESULT device_free(ATHDVLIB_DEVICE* device) {
    return ::athdv_device_free(device);
}

inline void device_get_identifier(const ATHDVLIB_DEVICE* device, ATHDVLIB_IDENTIFIER* identifier) {
    ::athdv_device_get_identifier(device, identifier);
}

inline RESULT device_get_reference(const ATHDVLIB_DEVICE* device, ASCII scheme, ATHDVLIB_REFERENCE* reference) {
    return ::athdv_device_get_reference(device, scheme, reference);
}

inline void device_get_metadata(const ATHDVLIB_DEVICE* device, ATHDVLIB_METADATA* metadata) {
    ::athdv_device_get_metadata(device, metadata);
}

inline void device_get_hwid(const ATHDVLIB_DEVICE* device, NUINT index, ATHDVLIB_IDENTIFIER* hwid) {
    ::athdv_device_get_hwid(device, index, hwid);
}

inline void device_get_capabilities(const ATHDVLIB_DEVICE* device, const ATHDVLIB_CAPABILITY** capabilities, NUINT* count) {
    ::athdv_device_get_capabilities(device, capabilities, count);
}

inline RESULT device_get_capability(const ATHDVLIB_DEVICE* device, ASCII scheme, ATHDVLIB_CAPABILITY* capability) {
    return ::athdv_device_get_capability(device, scheme, capability);
}

} /* namespace device */
} /* namespace catalyst */
#endif /* ATHDVLIB_HPP */
