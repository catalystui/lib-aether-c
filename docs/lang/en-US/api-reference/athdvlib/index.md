# ATHDVLIB

Native interaction-device references, discovery, independent resolution and capability access.

**C Header:** `athdvlib.h`  
**C++ Header:** `athdvlib.hpp`  
**Namespace:** `catalyst::device`  
**Library:** `athdv`  
**Dependencies:** CATALYST, CATMMLIB, CATTELIB; native system APIs.

## Model and ownership

Discovery is optional. A higher layer can supply a reference obtained independently through a native connector. Resolution acquires one device's identity, metadata and capability data without requiring a discovery collection. Discovery owns copies of its reference bytes; a resolved device owns independent metadata and reference storage. Releasing discovery does not invalidate resolved devices. Reference and metadata views returned by a device expire when it is freed. After failed release, retry release only; do not use borrowed views. Native identities can become stale or reused; no persistent physical identity or permission to operate the underlying device is implied.

The library does not infer physical versus logical interaction origin from the existence of an operating system endpoint, classify all devices into a closed taxonomy, interpret input events, configure displays or transfer raw reports. Crystal and higher layers interpret interaction data.

## Native reference schemes

`ATHDVLIB_REFERENCE` contains a named ASCII scheme, a borrowed byte extent and its size. The input extent must be readable. Text references contain exactly one terminated UTF-8 string, including its terminating zero in the size. Numeric references contain the native representation of the specified Catalyst scalar; alignment is not required. They are local to the originating OS and session, not serialized portable identifiers.

| Scheme | Payload | Notes |
| --- | --- | --- |
| `windows-hid` | UTF-8 HID interface path | SetupAPI resolves the exact HID interface. |
| `windows-raw-input` | CATALYST_NUINT | Raw Input device handle obtained by the caller; resolved to its HID interface where supported. |
| `windows-monitor` | UTF-8 active monitor interface path | Resolves the exact monitor endpoint. |
| `windows-display-name` | UTF-8 Win32 source name | Multiple active endpoints report ambiguity. |
| `windows-hmonitor` | CATALYST_NUINT | HMONITOR; multiple active endpoints report ambiguity. |
| `darwin-hid` | CATALYST_ULONG | I/O registry entry ID; resolves through IOKit. |
| `darwin-display` | CATALYST_UINT | Online CGDirectDisplayID. |
| `linux-sysfs` | UTF-8 sysfs path | Canonical or class alias for an evdev endpoint or connected DRM connector. |
| `linux-evdev` | UTF-8 character device path | Verified against kernel sysfs identity. |

Windows discovery emits HID interface paths and active monitor interface paths, or source names if no interface is exposed. Darwin discovery emits HID registry IDs and online CoreGraphics display IDs. Linux discovery emits canonical evdev and connected DRM paths. It does not read full device metadata. No general-purpose bus inventory or third-party runtime is included. Linux requires sysfs and procfs; access to a matching device node is required to expose an evdev path alias. Windows monitor path/name resolution scans only native monitor identities; Darwin online display matching prevents ambiguous EDID association.

Instance identifiers are named UTF-8 strings distinct from the native reference representation. Windows monitor and HID identifiers preserve native paths, source-only displays use `windows-display-source`; Darwin IDs use uppercase hexadecimal strings; Linux uses canonical paths. Hardware identifiers are model identifiers, not instance identifiers. Windows preserves up to sixteen native PnP hardware IDs (overflow is reported). Darwin preserves available HID or display model IDs. Linux exposes `linux-input` BUS:VID:PID and the original `linux-modalias` where available. Missing native metadata is not fabricated.

## Capabilities

Each `ATHDVLIB_CAPABILITY` has a scheme, status, data and byte size. Unknown schemes are not found. An advertised capability with unavailable data retains its scheme and native status with null data and zero size. A successful marker can have no payload. Consumers can enumerate or look up named entries; new schemes do not require new functions or a closed device type enumeration.

| Scheme | Payload |
| --- | --- |
| `input`, `output` | CATALYST_BOOL, native direction capability; false is an ordinary value. |
| `display` | Successful marker, no payload. |
| `display-edid` | Uninterpreted binary EDID, including extensions, where available. |
| `hid-usage` | ATHDVLIB_HID_USAGE: native usage page and usage. Windows HID top-level collection; Darwin primary HID usage. |
| `linux-evdev-ev`, `linux-evdev-key`, `linux-evdev-rel`, `linux-evdev-abs`, `linux-evdev-prop` | Native sysfs hexadecimal mask text with terminating zero. |

Linux direction is derived from native event types, not a normalized device class. Windows and Darwin use native HID information. EDID is acquired from the exact Windows monitor registry key, unambiguous public IOKit display information, or connected DRM binary attributes. EDID content is not decoded or synthesized. No private APIs are used. Built-in Apple Silicon display EDID can be unavailable.

## API

| Operation | Contract |
| --- | --- |
| `athdv_devices_enumerate` | Produce owned discovery storage, null on failure. |
| `athdv_devices_free` | Release discovery storage; retry on failure. |
| `athdv_devices_get_count` | Count references in live discovery storage. |
| `athdv_devices_get` | Copy a borrowed reference at a valid index. |
| `athdv_device_resolve` | Resolve a supported native reference independently; null on failure. |
| `athdv_device_free` | Release owned device storage; retry on failure. |
| `athdv_device_get_identifier` | Copy borrowed native instance identity. |
| `athdv_device_get_reference` | Borrow an available native reference in a requested scheme, clear output on absence. |
| `athdv_device_get_metadata` | Copy borrowed metadata views with independent field status and hardware ID count. |
| `athdv_device_get_hwid` | Copy a borrowed hardware identifier at a valid index when HWID status is success. |
| `athdv_device_get_capabilities` | Borrow the collection of named capability entries. |
| `athdv_device_get_capability` | Find an exact capability scheme; return its availability status. Unknown scheme clears the output. |

C++ inline wrappers forward these operations unchanged. All pointers, resource lifetimes, accessible extents and indices must meet preconditions; synchronize externally. Non-reporting accessors use already-established state. Text metadata values are null on non-success; hardware ID count is zero on non-success. Reference lookup clears scheme/data/size on failure. Capability lookup on a known unavailable property preserves its scheme/status and clears payload; unknown scheme clears scheme/data/size and sets status NOT_FOUND.

### Results

All reporting functions return the four-byte FDEFSPEC Result. The following contexts and reporting sites use the logical status/context/operation/detail order. Native status is mapped to Catalyst status; dependency detail is retained at allocation and cleanup sites.

| Context | Operation | Meaning |
| --- | --- | --- |
| 0x01 | 0x01 / 0x02 / 0x03 / 0x04 | Discovery allocation / cleanup failure / native discovery failure / success |
| 0x02 | 0x01 / 0x02 / 0x03 | Reference payload release / collection release / discovery storage release |
| 0x03 | 0x01 / 0x02 / 0x03 / 0x04 | Device allocation / cleanup failure / native resolution failure / success |
| 0x04 | 0x01 / 0x02 / 0x03 | Hardware ID release / EDID release / device storage release |
| 0x05 | 0x01 / 0x02 | Native reference found / not found |
| 0x06 | 0x01 / 0x02 | Named capability status / unknown scheme |

Unknown native reference schemes return ERROR_NOT_IMPLEMENTED. A malformed known reference extent returns ERROR_MALFORMED_INPUT. An absent device returns the native absence status; ambiguous monitor sources return ERROR_INVALID_STATE. No numeric handle or text identity is synthesized.

## Example

```c
ATHDVLIB_DEVICES* devices = 0;
ATHDVLIB_DEVICE* device = 0;
ATHDVLIB_REFERENCE reference;
CATALYST_RESULT result = athdv_devices_enumerate(&devices);
if (result.status == CATALYST_STATUS_CODE_SUCCESS) {
    if (athdv_devices_get_count(devices)) {
        athdv_devices_get(devices, 0, &reference);
        result = athdv_device_resolve(&reference, &device);
    }
    /* Handle a release failure by retrying; device remains independent. */
    result = athdv_devices_free(devices);
}
if (device) {
    ATHDVLIB_METADATA metadata;
    athdv_device_get_metadata(device, &metadata);
    /* Consume successful metadata/capability fields. */
    result = athdv_device_free(device);
}
```
