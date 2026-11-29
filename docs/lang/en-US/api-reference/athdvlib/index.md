# ATHDVLIB

Native display EDID retrieval and platform-independent extraction of display identification fields.

**C Header:** `athdvlib.h`  
**C++ Header:** `athdvlib.hpp`  
**Namespace:** `catalyst::device`  
**Library:** `athdv`  
**Dependencies:** CATALYST, CATMMLIB, CATTELIB; native system APIs for EDID acquisition.  
**Specification:** [FDEFSPEC](https://catalystui.org/specifications/languages/fdefspec/)

## Usage Notes

Aether exposes individual operations rather than device objects or discovery collections. The caller obtains a native display reference from the operating system or a native connector. References are borrowed, local to their originating system and session; they do not establish persistent physical identity or transfer ownership.

EDID (Extended Display Identification Data) acquisition copies the native bytes into caller-owned storage without interpreting them. The two extraction procedures operate independently of the source of the bytes and can be used without an available display or native acquisition backend. They read the EDID base block (128 bytes) and do not validate the entire record, its header, checksum or extension blocks. The caller must establish that the base block is readable before invoking either procedure.

Native references, input data, and writable outputs must have the documented extents and remain valid for the invocation. No allocation ownership crosses the ABI. Display configuration, presentation and interaction handling belong to Crystal.

For Aether-wide requirements, see [Assumptions](../../assumptions/index.md).

## Summary

| Macro | Meaning |
| --- | --- |
| [ATHDVLIB_API](#athdvlib_api) | Native export/import annotation. |

| Function | Behavior |
| --- | --- |
| [athdv_display_get_edid](#athdv_display_get_edid) | Retrieve raw native EDID bytes. |
| [athdv_edid_get_descriptor](#athdv_edid_get_descriptor) | Extract the display descriptor from an EDID base block. |
| [athdv_edid_get_manufacturer](#athdv_edid_get_manufacturer) | Extract the three-character manufacturer identifier from an EDID base block. |

## Macros

### ATHDVLIB_API

Export/import annotation for ATHDVLIB's C ABI. On Windows, `ATHDVLIB_EXPORTS` selects `__declspec(dllexport)` and `ATHDVLIB_USE_DLL` selects `__declspec(dllimport)`; otherwise the macro is empty. Static linking and non-Windows builds use an empty annotation.

## Functions

### athdv_display_get_edid

```c
CATALYST_RESULT athdv_display_get_edid(
    CATMMLIB_POINTER display,
    CATALYST_NUINT display_size,
    CATMMLIB_POINTERW output,
    CATALYST_NUINT capacity,
    CATALYST_NUINT* required
);
```

Retrieve the raw EDID associated with a native display. The platform backend determines the interpretation of the input reference; no scheme or type identifier is necessary. Input bytes are read in their native representation.

**Parameters:**

- `display`: Borrowed, readable native display representation with the extent specified by `display_size`.  
- `display_size`: Extent of the native representation in bytes.  
- `output`: Writable destination of `capacity` bytes, or null when `capacity` is zero. Must not overlap `display`.  
- `capacity`: Destination extent in bytes; zero for a null destination.  
- `required`: Writable byte-count output that must not overlap either buffer. Receives the required count on success or insufficient destination capacity; zero on other failures.

A null destination and zero capacity request the required size without copying. Insufficient capacity leaves the destination unchanged and returns the required byte count. Other failures leave the destination unchanged and return zero in `required`. No terminator is appended to the binary output. Display state may change between invocations; a subsequent copy can report a different required extent or another outcome.

**Native representations:**

| System | Input | Acquisition |
| --- | --- | --- |
| Windows | Address of an `HMONITOR` value; extent `sizeof(HMONITOR)`. | Resolve the active monitor interface through User32 and SetupAPI; read binary `EDID` from its registry key. Multiple active interfaces are rejected as ambiguous. |
| macOS | Address of a `CGDirectDisplayID` value; extent `sizeof(CGDirectDisplayID)`. | Match the online display's vendor, model and available serial identifier to an IOKit display dictionary. Ambiguous associations are rejected. |
| Linux | A nonempty terminated UTF-8 DRM connector directory path; extent includes the terminating zero. | Read the connector's binary `edid` sysfs attribute. |
| Other targets | No acquisition implementation currently provided. | Return `ERROR_NOT_IMPLEMENTED`. |

The scalar representations are copied from bytes, so their source need not have native scalar alignment. On Windows and Linux acquisition uses bounded temporary storage for at most 32768 EDID bytes. Windows additionally uses an 8192-byte native interface-detail buffer; Linux requires the constructed attribute path to fit `PATH_MAX`. macOS uses CoreGraphics, IOKit and CoreFoundation and allocates the online-display list through CATMMLIB. A successful acquisition does not establish the validity or minimum length of an EDID base block. Before extracting fields, ensure at least 128 returned bytes are readable.

For example, on Windows, given a native monitor handle:

```c
HMONITOR monitor;
CATALYST_NUINT required;
CATALYST_RESULT result;

monitor = MonitorFromPoint(point, MONITOR_DEFAULTTONULL);
result = athdv_display_get_edid(&monitor, sizeof(monitor), 0, 0, &required);
```

Here `point` is a caller-supplied Win32 `POINT` and the native declarations are provided by `windows.h`. The same size-query contract applies to Darwin display IDs and Linux connector paths. The caller provides storage for the second invocation.

**C++ equivalent:** `catalyst::device::display_get_edid`.

**Context:** `0x01`

**Results:**

Native acquisition uses distinct operation codes for Linux, Windows, macOS and the unimplemented backend. Native error mappings use Catalyst status codes; propagated Core details are retained. Only the shared capacity-check result `0x90010300` reports an insufficient destination and a nonzero required size.

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x88010100` | `ERROR_NOT_FOUND`: No EDID bytes available | Check acquired EDID length | — |
| `0x00010200` | `SUCCESS` | Size query | — |
| `0x90010300` | `ERROR_BUFFER_OVERFLOW`: Insufficient capacity; required returned | Check destination capacity | — |
| `0x00010400` | `SUCCESS` | Copy EDID bytes | — |
| `0x85017000` | `ERROR_NOT_IMPLEMENTED` | No native acquisition backend | — |
| `0x83013000` | `ERROR_MALFORMED_INPUT`: Incorrect handle extent | Validate native representation (Windows) | — |
| `0x83015000` | `ERROR_MALFORMED_INPUT`: Incorrect display ID extent | Validate native representation (macOS) | — |
| `0x83011000` | `ERROR_MALFORMED_INPUT`: Empty or unterminated connector path | Validate native representation (Linux) | — |
| `0x83011100` | `ERROR_MALFORMED_INPUT`: Embedded zero | Validate connector path (Linux) | — |
| `0x83011206` | `ERROR_MALFORMED_INPUT` | Validate connector UTF-8 (Linux) | CATTELIB decoder operation `0x06` (Missing continuation byte in a two-byte sequence) |
| `0x83011207` | `ERROR_MALFORMED_INPUT` | Validate connector UTF-8 (Linux) | CATTELIB decoder operation `0x07` (Invalid continuation byte in a two-byte sequence) |
| `0x83011209` | `ERROR_MALFORMED_INPUT` | Validate connector UTF-8 (Linux) | CATTELIB decoder operation `0x09` (Missing continuation unit in a three-byte sequence) |
| `0x8301120A` | `ERROR_MALFORMED_INPUT` | Validate connector UTF-8 (Linux) | CATTELIB decoder operation `0x0A` (Invalid first continuation unit in a three-byte sequence) |
| `0x8301120B` | `ERROR_MALFORMED_INPUT` | Validate connector UTF-8 (Linux) | CATTELIB decoder operation `0x0B` (Invalid second continuation unit in a three-byte sequence) |
| `0x8301120C` | `ERROR_MALFORMED_INPUT` | Validate connector UTF-8 (Linux) | CATTELIB decoder operation `0x0C` (Overlong three-byte sequence) |
| `0x8301120D` | `ERROR_MALFORMED_INPUT` | Validate connector UTF-8 (Linux) | CATTELIB decoder operation `0x0D` (Surrogate scalar) |
| `0x8301120F` | `ERROR_MALFORMED_INPUT` | Validate connector UTF-8 (Linux) | CATTELIB decoder operation `0x0F` (Missing continuation unit in a four-byte sequence) |
| `0x83011210` | `ERROR_MALFORMED_INPUT` | Validate connector UTF-8 (Linux) | CATTELIB decoder operation `0x10` (Invalid first continuation unit in a four-byte sequence) |
| `0x83011211` | `ERROR_MALFORMED_INPUT` | Validate connector UTF-8 (Linux) | CATTELIB decoder operation `0x11` (Invalid second continuation unit in a four-byte sequence) |
| `0x83011212` | `ERROR_MALFORMED_INPUT` | Validate connector UTF-8 (Linux) | CATTELIB decoder operation `0x12` (Invalid third continuation unit in a four-byte sequence) |
| `0x83011213` | `ERROR_MALFORMED_INPUT` | Validate connector UTF-8 (Linux) | CATTELIB decoder operation `0x13` (Overlong four-byte sequence) |
| `0x83011214` | `ERROR_MALFORMED_INPUT` | Validate connector UTF-8 (Linux) | CATTELIB decoder operation `0x14` (Scalar outside Unicode range) |
| `0x83011216` | `ERROR_MALFORMED_INPUT` | Validate connector UTF-8 (Linux) | CATTELIB decoder operation `0x16` (Invalid leading unit) |
| `0x90011300` | `ERROR_BUFFER_OVERFLOW`: Path exceeds native extent | Construct EDID attribute path (Linux) | — |
| `0x84011400` | `ERROR_ACCESS_DENIED` | Open EDID attribute (Linux) | — |
| `0x86011400` | `ERROR_SYSTEM_NOT_SUPPORTED` | Open EDID attribute (Linux) | — |
| `0x88011400` | `ERROR_NOT_FOUND` | Open EDID attribute (Linux) | — |
| `0x88013400` | `ERROR_NOT_FOUND` | Match active monitor interface (Windows): No active interface | — |
| `0x89011400` | `ERROR_INTERRUPTED` | Open EDID attribute (Linux) | — |
| `0x91011400` | `ERROR_ALLOCATION_FAILED` | Open EDID attribute (Linux) | — |
| `0xA0011400` | `ERROR_IO_ERROR` | Open EDID attribute (Linux) | — |
| `0x84011500` | `ERROR_ACCESS_DENIED` | Read EDID attribute (Linux) | — |
| `0x84013500` | `ERROR_ACCESS_DENIED` | Create device information list (Windows) | — |
| `0x84015500` | `ERROR_ACCESS_DENIED` | Allocate online display list (macOS) | — |
| `0x86011500` | `ERROR_SYSTEM_NOT_SUPPORTED` | Read EDID attribute (Linux) | — |
| `0x86013500` | `ERROR_SYSTEM_NOT_SUPPORTED` | Create device information list (Windows) | — |
| `0x86015500` | `ERROR_SYSTEM_NOT_SUPPORTED` | Allocate online display list (macOS) | — |
| `0x88011500` | `ERROR_NOT_FOUND` | Read EDID attribute (Linux) | — |
| `0x88013500` | `ERROR_NOT_FOUND` | Create device information list (Windows) | — |
| `0x89011500` | `ERROR_INTERRUPTED` | Read EDID attribute (Linux) | — |
| `0x89013500` | `ERROR_INTERRUPTED` | Create device information list (Windows) | — |
| `0x91011500` | `ERROR_ALLOCATION_FAILED` | Read EDID attribute (Linux) | — |
| `0x91013500` | `ERROR_ALLOCATION_FAILED` | Create device information list (Windows) | — |
| `0x91015500` | `ERROR_ALLOCATION_FAILED` | Allocate online display list (macOS) | — |
| `0xA0011500` | `ERROR_IO_ERROR` | Read EDID attribute (Linux) | — |
| `0xA0013500` | `ERROR_IO_ERROR` | Create device information list (Windows) | — |
| `0x84011600` | `ERROR_ACCESS_DENIED` | Close EDID attribute (Linux) | — |
| `0x84015600` | `ERROR_ACCESS_DENIED` | Release online display list (macOS) | — |
| `0x86011600` | `ERROR_SYSTEM_NOT_SUPPORTED` | Close EDID attribute (Linux) | — |
| `0x88011600` | `ERROR_NOT_FOUND` | Close EDID attribute (Linux) | — |
| `0x89011600` | `ERROR_INTERRUPTED` | Close EDID attribute (Linux) | — |
| `0x91011600` | `ERROR_ALLOCATION_FAILED` | Close EDID attribute (Linux) | — |
| `0xA0011600` | `ERROR_IO_ERROR` | Close EDID attribute (Linux) | — |
| `0x83011700` | `ERROR_MALFORMED_INPUT`: More than 32768 bytes | Check EDID data extent (Linux) | — |
| `0x88013100` | `ERROR_NOT_FOUND`: Null handle or offline display | Check display handle (Windows) | — |
| `0x88015100` | `ERROR_NOT_FOUND`: Null handle or offline display | Check display handle (macOS) | — |
| `0x84013200` | `ERROR_ACCESS_DENIED` | Retrieve monitor information (Windows) | — |
| `0x86013200` | `ERROR_SYSTEM_NOT_SUPPORTED` | Retrieve monitor information (Windows) | — |
| `0x88013200` | `ERROR_NOT_FOUND` | Retrieve monitor information (Windows) | — |
| `0x88015200` | `ERROR_NOT_FOUND` | Retrieve display vendor (macOS): No vendor identifier | — |
| `0x89013200` | `ERROR_INTERRUPTED` | Retrieve monitor information (Windows) | — |
| `0x91013200` | `ERROR_ALLOCATION_FAILED` | Retrieve monitor information (Windows) | — |
| `0xA0013200` | `ERROR_IO_ERROR` | Retrieve monitor information (Windows) | — |
| `0x82013300` | `ERROR_INVALID_STATE`: Multiple active interfaces | Match active monitor interface (Windows) | — |
| `0x84013700` | `ERROR_ACCESS_DENIED` | Open device interface (Windows) | — |
| `0x86013700` | `ERROR_SYSTEM_NOT_SUPPORTED` | Open device interface (Windows) | — |
| `0x88013700` | `ERROR_NOT_FOUND` | Open device interface (Windows) | — |
| `0x88015700` | `ERROR_NOT_FOUND` | Validate online display association (macOS): Display no longer present | — |
| `0x89013700` | `ERROR_INTERRUPTED` | Open device interface (Windows) | — |
| `0x91013700` | `ERROR_ALLOCATION_FAILED` | Open device interface (Windows) | — |
| `0xA0013700` | `ERROR_IO_ERROR` | Open device interface (Windows) | — |
| `0xA0015700` | `ERROR_IO_ERROR` | Retrieve online display list (macOS) | — |
| `0x84013800` | `ERROR_ACCESS_DENIED` | Retrieve device interface detail (Windows) | — |
| `0x86013800` | `ERROR_SYSTEM_NOT_SUPPORTED` | Retrieve device interface detail (Windows) | — |
| `0x88013800` | `ERROR_NOT_FOUND` | Retrieve device interface detail (Windows) | — |
| `0x89013800` | `ERROR_INTERRUPTED` | Retrieve device interface detail (Windows) | — |
| `0x91013800` | `ERROR_ALLOCATION_FAILED` | Retrieve device interface detail (Windows) | — |
| `0x91015800` | `ERROR_ALLOCATION_FAILED` | Create IOKit matching dictionary (macOS) | — |
| `0xA0013800` | `ERROR_IO_ERROR` | Retrieve device interface detail (Windows) | — |
| `0x84013900` | `ERROR_ACCESS_DENIED` | Open device registry key (Windows) | — |
| `0x86013900` | `ERROR_SYSTEM_NOT_SUPPORTED` | Open device registry key (Windows) | — |
| `0x88013900` | `ERROR_NOT_FOUND` | Open device registry key (Windows) | — |
| `0x89013900` | `ERROR_INTERRUPTED` | Open device registry key (Windows) | — |
| `0x91013900` | `ERROR_ALLOCATION_FAILED` | Open device registry key (Windows) | — |
| `0xA0013900` | `ERROR_IO_ERROR` | Open device registry key (Windows) | — |
| `0xA0015900` | `ERROR_IO_ERROR` | Retrieve IOKit matching services (macOS) | — |
| `0x84013A00` | `ERROR_ACCESS_DENIED` | Read registry EDID (Windows) | — |
| `0x86013A00` | `ERROR_SYSTEM_NOT_SUPPORTED` | Read registry EDID (Windows) | — |
| `0x88013A00` | `ERROR_NOT_FOUND` | Read registry EDID (Windows) | — |
| `0x89013A00` | `ERROR_INTERRUPTED` | Read registry EDID (Windows) | — |
| `0x91013A00` | `ERROR_ALLOCATION_FAILED` | Read registry EDID (Windows) | — |
| `0xA0013A00` | `ERROR_IO_ERROR` | Read registry EDID (Windows) | — |
| `0x84013B00` | `ERROR_ACCESS_DENIED` | Close registry key (Windows) | — |
| `0x86013B00` | `ERROR_SYSTEM_NOT_SUPPORTED` | Close registry key (Windows) | — |
| `0x88013B00` | `ERROR_NOT_FOUND` | Close registry key (Windows) | — |
| `0x88015B00` | `ERROR_NOT_FOUND` | Match display dictionary (macOS): No matching dictionary | — |
| `0x89013B00` | `ERROR_INTERRUPTED` | Close registry key (Windows) | — |
| `0x91013B00` | `ERROR_ALLOCATION_FAILED` | Close registry key (Windows) | — |
| `0xA0013B00` | `ERROR_IO_ERROR` | Close registry key (Windows) | — |
| `0x84013D00` | `ERROR_ACCESS_DENIED` | Destroy device information list (Windows) | — |
| `0x86013D00` | `ERROR_SYSTEM_NOT_SUPPORTED` | Destroy device information list (Windows) | — |
| `0x88013D00` | `ERROR_NOT_FOUND` | Destroy device information list (Windows) | — |
| `0x89013D00` | `ERROR_INTERRUPTED` | Destroy device information list (Windows) | — |
| `0x91013D00` | `ERROR_ALLOCATION_FAILED` | Destroy device information list (Windows) | — |
| `0xA0013D00` | `ERROR_IO_ERROR` | Destroy device information list (Windows) | — |
| `0x83013C00` | `ERROR_MALFORMED_INPUT`: Unexpected registry type or extent | Validate registry EDID (Windows) | — |
| `0xA0015300` | `ERROR_IO_ERROR` | Query online display count (macOS) | — |
| `0x90015400` | `ERROR_BUFFER_OVERFLOW`: Unrepresentable extent | Measure display list (macOS) | — |
| `0x90015500` | `ERROR_BUFFER_OVERFLOW` | Allocate online display list (macOS) | — |
| `0x82015600` | `ERROR_INVALID_STATE` | Release online display list (macOS) | — |
| `0x82015700` | `ERROR_INVALID_STATE`: Indistinguishable displays | Validate online display association (macOS) | — |
| `0x82015A00` | `ERROR_INVALID_STATE`: Multiple matching dictionaries | Match display dictionary (macOS) | — |
| `0x88015C00` | `ERROR_NOT_FOUND`: Property absent | Retrieve EDID property (macOS) | — |
| `0x83015D00` | `ERROR_MALFORMED_INPUT`: Not CFData | Validate EDID property type (macOS) | — |
| `0x90015E00` | `ERROR_BUFFER_OVERFLOW`: Unrepresentable extent | Measure EDID data (macOS) | — |
| `0xA0015F00` | `ERROR_IO_ERROR` | Release IOKit display service (macOS) | — |
| `0xA0016000` | `ERROR_IO_ERROR` | Release IOKit iterator (macOS) | — |

**See Also:** [athdv_edid_get_descriptor](#athdv_edid_get_descriptor), [athdv_edid_get_manufacturer](#athdv_edid_get_manufacturer)

### athdv_edid_get_descriptor

```c
void athdv_edid_get_descriptor(
    CATMMLIB_POINTER edid,
    CATALYST_ASCIIW output
);
```

Extract the first decodable display-name descriptor from the EDID base block. Inspect the four 18-byte descriptor blocks at offsets `0x36`, `0x48`, `0x5A` and `0x6C` in order. A candidate starts with three zero bytes followed by `FC 00` or the accepted alternate tag placement `00 FC`. The following 13 bytes are its name field.

Extraction stops at the first newline (`0x0A`) or zero within the field, or at the end of the field. Characters before termination must be printable ASCII (`0x20`–`0x7E`). Leading and trailing ASCII spaces are removed. Empty or undecodable candidates are skipped; no suitable candidate produces an empty string.

**Parameters:**

- `edid`: Borrowed, readable input of at least 128 bytes containing the EDID base block.  
- `output`: Writable storage for at least 14 ASCII code units, including termination. Must not overlap the input.

The procedure writes a null-terminated string of zero to thirteen ASCII characters. Storage after the terminator is unspecified and is not cleared. It neither allocates nor reports a Result, and does not access any native system facility.

**C++ equivalent:** `catalyst::device::edid_get_descriptor`.

**See Also:** [athdv_display_get_edid](#athdv_display_get_edid), [athdv_edid_get_manufacturer](#athdv_edid_get_manufacturer)

### athdv_edid_get_manufacturer

```c
void athdv_edid_get_manufacturer(
    CATMMLIB_POINTER edid,
    CATALYST_ASCIIW output
);
```

Extract the three-character EISA manufacturer identifier encoded in EDID bytes `0x08` and `0x09`. The identifier consists of three five-bit letter values, in the specified EDID byte order. Values 1 through 26 correspond to uppercase ASCII A through Z. Any other letter value produces an empty string; the unused high bit is not part of the three letters.

**Parameters:**

- `edid`: Borrowed, readable input of at least 128 bytes containing the EDID base block.  
- `output`: Writable storage for at least four ASCII code units, including termination. Must not overlap the input.

The procedure writes either three uppercase ASCII characters and a terminating zero, or a terminating zero alone. Storage after the terminator is unspecified and is not cleared. Extraction uses byte arithmetic, without requiring a 16-bit or wider representation. It does not resolve the manufacturer identifier into a company name or validate the complete EDID.

**C90 / C99+:** Given a readable EDID base block, both extraction procedures use the same caller-owned storage:

```c
CATALYST_ASCII_CODE_UNIT descriptor[14];
CATALYST_ASCII_CODE_UNIT manufacturer[4];

athdv_edid_get_descriptor(edid, descriptor);
athdv_edid_get_manufacturer(edid, manufacturer);
```

**C++ equivalent:** `catalyst::device::edid_get_manufacturer`.

**See Also:** [athdv_edid_get_descriptor](#athdv_edid_get_descriptor)
