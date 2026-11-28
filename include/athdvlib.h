#ifndef ATHDVLIB_H
#define ATHDVLIB_H
#include "catalyst.h"
#include "catmmlib.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Export API */
#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(ATHDVLIB_EXPORTS)
        #define ATHDVLIB_API __declspec(dllexport)
    #elif defined(ATHDVLIB_USE_DLL)
        #define ATHDVLIB_API __declspec(dllimport)
    #else
        #define ATHDVLIB_API
    #endif
#else
    #define ATHDVLIB_API
#endif

typedef struct ATHDVLIB_DEVICE ATHDVLIB_DEVICE;
typedef struct ATHDVLIB_DEVICES ATHDVLIB_DEVICES;

/** A native instance or hardware identifier; strings are borrowed. */
typedef struct ATHDVLIB_IDENTIFIER {
    CATALYST_ASCII scheme;
    CATALYST_UTF8 value;
} ATHDVLIB_IDENTIFIER;

/** A native device reference; the scheme defines the payload representation. */
typedef struct ATHDVLIB_REFERENCE {
    CATALYST_ASCII scheme;
    CATMMLIB_POINTER data;
    CATALYST_NUINT size;
} ATHDVLIB_REFERENCE;

/** A metadata field with independent availability; value is null on failure. */
typedef struct ATHDVLIB_TEXT {
    CATALYST_STATUS_CODE status;
    CATALYST_UTF8 value;
} ATHDVLIB_TEXT;

/** Common device metadata, borrowed from a resolved device. */
typedef struct ATHDVLIB_METADATA {
    ATHDVLIB_TEXT serial, manufacturer, product, descriptor, revision;
    CATALYST_STATUS_CODE hwid_status;
    CATALYST_NUINT hwid_count;
} ATHDVLIB_METADATA;

/** A named native capability; status describes availability of its borrowed payload. */
typedef struct ATHDVLIB_CAPABILITY {
    CATALYST_ASCII scheme;
    CATALYST_STATUS_CODE status;
    CATMMLIB_POINTER data;
    CATALYST_NUINT size;
} ATHDVLIB_CAPABILITY;

#if CATALYST_SUPPORTS_16BIT
/** Native HID usage page and usage, without interpretation. */
typedef struct ATHDVLIB_HID_USAGE {
    CATALYST_USHORT page;
    CATALYST_USHORT usage;
} ATHDVLIB_HID_USAGE;
#endif

/* Pointers, accessible extents, output slots, live resources and indices
 * must satisfy the documented contract. Synchronize access externally.
 * Native identity is not an acquired communication resource. */

/** Discover owned native reference storage; null on failure. */
ATHDVLIB_API CATALYST_RESULT athdv_devices_enumerate(ATHDVLIB_DEVICES** devices);

/** Release discovery storage; retry on failure. Borrowed references expire. */
ATHDVLIB_API CATALYST_RESULT athdv_devices_free(ATHDVLIB_DEVICES* devices);

/** Count references in live discovery storage. */
ATHDVLIB_API CATALYST_NUINT athdv_devices_get_count(const ATHDVLIB_DEVICES* devices);

/** Copy a borrowed native reference at a valid index. */
ATHDVLIB_API void athdv_devices_get(const ATHDVLIB_DEVICES* devices, CATALYST_NUINT index, ATHDVLIB_REFERENCE* reference);

/** Resolve a native reference to an independently owned device; null on failure. */
ATHDVLIB_API CATALYST_RESULT athdv_device_resolve(const ATHDVLIB_REFERENCE* reference, ATHDVLIB_DEVICE** device);

/** Release a resolved device; retry on failure. Does not close caller-owned native handles. */
ATHDVLIB_API CATALYST_RESULT athdv_device_free(ATHDVLIB_DEVICE* device);

/** Copy the borrowed native instance identity. */
ATHDVLIB_API void athdv_device_get_identifier(const ATHDVLIB_DEVICE* device, ATHDVLIB_IDENTIFIER* identifier);

/** Borrow a reference in the requested scheme; zero fields on failure. */
ATHDVLIB_API CATALYST_RESULT athdv_device_get_reference(const ATHDVLIB_DEVICE* device, CATALYST_ASCII scheme, ATHDVLIB_REFERENCE* reference);

/** Copy metadata views with independent availability. */
ATHDVLIB_API void athdv_device_get_metadata(const ATHDVLIB_DEVICE* device, ATHDVLIB_METADATA* metadata);

/** Borrow a hardware identifier at a valid index from successful metadata. */
ATHDVLIB_API void athdv_device_get_hwid(const ATHDVLIB_DEVICE* device, CATALYST_NUINT index, ATHDVLIB_IDENTIFIER* hwid);

/** Borrow the collection of named native capabilities. */
ATHDVLIB_API void athdv_device_get_capabilities(const ATHDVLIB_DEVICE* device, const ATHDVLIB_CAPABILITY** capabilities, CATALYST_NUINT* count);

/** Look up a named capability; clear payload on failure. */
ATHDVLIB_API CATALYST_RESULT athdv_device_get_capability(const ATHDVLIB_DEVICE* device, CATALYST_ASCII scheme, ATHDVLIB_CAPABILITY* capability);

#ifdef __cplusplus
} /* extern C */
#endif
#endif /* ATHDVLIB_H */
