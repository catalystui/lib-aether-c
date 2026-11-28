#ifndef ATHDVLIB_NATIVE_HPP
#define ATHDVLIB_NATIVE_HPP
#include "athdvlib.h"
#include "catalyst.hpp"
#include "catmmlib.h"
#include "cattelib.h"
#include "athdvlib.display.hpp"
#include "cmakecfg.h"

struct ATHDVLIB_NATIVE_TEXT {
    catalyst::STATUS_CODE status;
    CATALYST_UTF8_CODE_UNIT value[1024];
};

struct ATHDVLIB_DEVICE {
    CATALYST_ASCII scheme;
#if TARGET_PLATFORM_LINUX
    CATALYST_UTF8_CODE_UNIT identity[4096];
#else
    CATALYST_UTF8_CODE_UNIT identity[1024];
#endif
    ATHDVLIB_NATIVE_TEXT serial, manufacturer, product, descriptor, revision;
    CATALYST_ASCII hwid_scheme;
    ATHDVLIB_NATIVE_TEXT* hwids;
    catalyst::NUINT hwid_count;
    catalyst::STATUS_CODE hwid_status, capability_status;
    CATALYST_BOOL input, output;
    ATHDVLIB_DISPLAY display;
    ATHDVLIB_REFERENCE references[4];
    catalyst::NUINT reference_count;
    ATHDVLIB_CAPABILITY capabilities[10];
    catalyst::NUINT capability_count;
#if CATALYST_SUPPORTS_16BIT
    ATHDVLIB_HID_USAGE usage;
    catalyst::STATUS_CODE usage_status;
#endif
#if TARGET_PLATFORM_DARWIN
    CATALYST_ULONG registry_id;
    CATALYST_UINT display_id;
#elif TARGET_PLATFORM_WIN32
    ATHDVLIB_NATIVE_TEXT source;
    catalyst::NUINT raw_input;
#elif TARGET_PLATFORM_LINUX
    ATHDVLIB_NATIVE_TEXT masks[5];
    CATALYST_UTF8_CODE_UNIT evdev_path[64];
#endif
};

struct ATHDVLIB_DEVICES {
    ATHDVLIB_REFERENCE* data;
    catalyst::NUINT count, capacity;
};

static inline catalyst::BOOL athdv_equal(const CATALYST_BYTE* a, const CATALYST_BYTE* b) {
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b ? CATALYST_TRUE : CATALYST_FALSE;
}

static inline catalyst::BOOL athdv_scheme(CATALYST_ASCII a, const char* b) {
    return athdv_equal((const CATALYST_BYTE*) a, (const CATALYST_BYTE*) b);
}

static inline catalyst::NUINT athdv_extent(const CATALYST_BYTE* text) {
    const CATALYST_BYTE* end = text;
    while (*end) ++end;
    return (catalyst::NUINT) (end - text);
}

/* Verify the bounded text payload before calling terminated-text operations. */
static inline catalyst::STATUS_CODE athdv_reference_text(const ATHDVLIB_REFERENCE* ref) {
    if (!ref->size || !ref->data) return CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT;
    const CATALYST_BYTE* bytes = (const CATALYST_BYTE*) ref->data;
    for (catalyst::NUINT j = 0; j < ref->size; ++j) {
        if (!bytes[j]) {
            if (!j || j != ref->size - 1) return CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT;
            catalyst::NUINT length = 0;
            return catte_utf8_length((CATALYST_UTF8) bytes, &length).status;
        }
    }
    return CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT;
}

static inline catalyst::STATUS_CODE athdv_native_hwid_alloc(ATHDVLIB_DEVICE* device, catalyst::NUINT count) {
    CATMMLIB_POINTERW memory = 0;
    catalyst::RESULT r = catmm_alloc(&memory, count * sizeof(ATHDVLIB_NATIVE_TEXT));
    if (!CATALYST_STATUS_CODE_IS_SUCCESS(r.status)) return r.status;
    device->hwids = (ATHDVLIB_NATIVE_TEXT*) memory;
    return CATALYST_STATUS_CODE_SUCCESS;
}

/* Only backend-defined, bounded sets of references/capabilities are published. */
static inline void athdv_reference_add(ATHDVLIB_DEVICE* device, const char* scheme, CATMMLIB_POINTER data, catalyst::NUINT size) {
    ATHDVLIB_REFERENCE* ref = &device->references[device->reference_count++];
    ref->scheme = (CATALYST_ASCII) scheme; ref->data = data; ref->size = size;
}

static inline void athdv_reference_add_text(ATHDVLIB_DEVICE* device, const char* scheme, CATALYST_UTF8 value) {
    athdv_reference_add(device, scheme, value, athdv_extent((const CATALYST_BYTE*) value) + 1);
}

static inline void athdv_capability_add(ATHDVLIB_DEVICE* device, const char* scheme, catalyst::STATUS_CODE status, CATMMLIB_POINTER data, catalyst::NUINT size) {
    ATHDVLIB_CAPABILITY* cap = &device->capabilities[device->capability_count++];
    cap->scheme = (CATALYST_ASCII) scheme; cap->status = status;
    cap->data = status == CATALYST_STATUS_CODE_SUCCESS ? data : 0;
    cap->size = status == CATALYST_STATUS_CODE_SUCCESS ? size : 0;
}

catalyst::STATUS_CODE athdv_native_discover(ATHDVLIB_DEVICES* devices);
catalyst::STATUS_CODE athdv_native_resolve(const ATHDVLIB_REFERENCE* reference, ATHDVLIB_DEVICE* device);
catalyst::STATUS_CODE athdv_discovery_add(ATHDVLIB_DEVICES* devices, const char* scheme, CATMMLIB_POINTER data, catalyst::NUINT size);
#endif
