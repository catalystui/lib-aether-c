# ATHIDLIB

Provides native system identification.

**C Header:** `athidlib.h`  
**C++ Header:** `athidlib.hpp`  
**Namespace:** `catalyst`  
**Library:** `athid`  
**Dependencies:** CATALYST, CATMMLIB, CATTELIB, CATSTLIB; CATCVLIB and Windows system and registry APIs on Windows, or POSIX system APIs.  
**Specification:** [FDEFSPEC](https://catalystui.org/specifications/languages/fdefspec/)

## Usage Notes

Successful output queries return null-terminated UTF-8. The caller owns the destination; capacity and required size include the terminating zero and count code units, not codepoints. A null destination with zero capacity requests only the required size. Otherwise the destination must be writable for the specified capacity, and the required-size pointer must always be writable and non-overlapping. An insufficient destination is unchanged and the required capacity is returned; an unrepresentable extent or other failure sets `required` to zero. No output is valid on other failures. Values may change between invocations; callers may retry after a short-buffer result. No allocation ownership crosses the ABI. Native byte strings are validated and measured through temporary CATSTLIB strings; Windows UTF-16 code units are translated explicitly, decoded through CATTELIB, and appended through CATSTLIB. Native retrieval buffers normally fit on the stack and grow through CATMMLIB if needed. String allocation, mutation, or release may fail. Cleanup failures replace success or short-buffer results; an earlier failure is retained unless cleanup has greater severity. A cleanup failure after a successful copy may leave bytes in the destination; they are not a valid output on failure.

Availability depends on the native system. The architecture describes the system-reported architecture, which may differ from the executable ABI and may be affected by Linux UTS namespaces or execution personalities. Windows uses `IsWow64Process2` where available and `GetNativeSystemInfo` otherwise; the latter may not distinguish every emulation environment. Darwin queries `hw.optional.arm64` before using `uname().machine`, so the host can be identified under Rosetta. Linux translates native `uname().machine` values at the OS boundary. Native textual identifier processing failures return `UNKNOWN`. The unsupported backend returns `UNKNOWN` for all three numeric queries and `ERROR_NOT_IMPLEMENTED` for text queries. The compiled system family is returned directly on implemented targets; the current fallback does not identify a known unsupported family. These values are not stable hardware identifiers.

For Aether-wide requirements, see [Assumptions](../../assumptions/index.md).

## Summary

| Type | Meaning |
| --- | --- |
| [ATHIDLIB_SYSTEM](#athidlib_system) | Byte-backed system family. |
| [ATHIDLIB_ARCHITECTURE](#athidlib_architecture) | Byte-backed native architecture. |
| [ATHIDLIB_DISPLAY_SERVER](#athidlib_display_server) | Byte-backed display server identifier. |

| Macro | Meaning |
| --- | --- |
| [ATHIDLIB_API](#athidlib_api) | Native export/import annotation. |

| Function | Behavior |
| --- | --- |
| [athid_system_get_type](#athid_system_get_type) | Retrieve operating system family. |
| [athid_system_get_name](#athid_system_get_name) | Retrieve operating system name. |
| [athid_system_get_version](#athid_system_get_version) | Retrieve operating system version. |
| [athid_system_get_distribution](#athid_system_get_distribution) | Retrieve operating system distribution name. |
| [athid_system_get_distribution_version](#athid_system_get_distribution_version) | Retrieve operating system distribution version. |
| [athid_system_get_architecture](#athid_system_get_architecture) | Retrieve native system architecture. |
| [athid_system_get_hostname](#athid_system_get_hostname) | Retrieve system hostname. |
| [athid_system_get_display_server](#athid_system_get_display_server) | Retrieve system display server. |

## Types

### ATHIDLIB_SYSTEM

An operating system family. The representation is exactly one Catalyst byte; unassigned identifiers are reserved. The constants are not native C enum types.

```c
typedef CATALYST_BYTE ATHIDLIB_SYSTEM;

#define ATHIDLIB_SYSTEM_UNKNOWN 0x00
#define ATHIDLIB_SYSTEM_WINDOWS 0x01
#define ATHIDLIB_SYSTEM_DARWIN 0x02
#define ATHIDLIB_SYSTEM_LINUX 0x03
#define ATHIDLIB_SYSTEM_UNSUPPORTED 0xFF
```

| Constant | Value | Meaning |
| --- | --- | --- |
| `ATHIDLIB_SYSTEM_UNKNOWN` | `0x00` | Unable to determine family. |
| `ATHIDLIB_SYSTEM_WINDOWS` | `0x01` | Windows. |
| `ATHIDLIB_SYSTEM_DARWIN` | `0x02` | Darwin. |
| `ATHIDLIB_SYSTEM_LINUX` | `0x03` | Linux. |
| `ATHIDLIB_SYSTEM_UNSUPPORTED` | `0xFF` | Identified family outside the supported set. |

**C++ equivalent:** `catalyst::SYSTEM`.

### ATHIDLIB_ARCHITECTURE

A native system architecture. The representation is exactly one Catalyst byte; unassigned identifiers are reserved. The constants are not native C enum types.

```c
typedef CATALYST_BYTE ATHIDLIB_ARCHITECTURE;

#define ATHIDLIB_ARCHITECTURE_UNKNOWN 0x00
#define ATHIDLIB_ARCHITECTURE_X86 0x01
#define ATHIDLIB_ARCHITECTURE_X64 0x02
#define ATHIDLIB_ARCHITECTURE_ARM 0x03
#define ATHIDLIB_ARCHITECTURE_ARM64 0x04
#define ATHIDLIB_ARCHITECTURE_UNSUPPORTED 0xFF
```

| Constant | Value | Meaning |
| --- | --- | --- |
| `ATHIDLIB_ARCHITECTURE_UNKNOWN` | `0x00` | Unable to determine architecture. |
| `ATHIDLIB_ARCHITECTURE_X86` | `0x01` | 32-bit x86. |
| `ATHIDLIB_ARCHITECTURE_X64` | `0x02` | 64-bit x86. |
| `ATHIDLIB_ARCHITECTURE_ARM` | `0x03` | 32-bit ARM. |
| `ATHIDLIB_ARCHITECTURE_ARM64` | `0x04` | 64-bit ARM. |
| `ATHIDLIB_ARCHITECTURE_UNSUPPORTED` | `0xFF` | Identified architecture outside the supported set. |

**C++ equivalent:** `catalyst::ARCHITECTURE`.

### ATHIDLIB_DISPLAY_SERVER

A system display server identifier. The representation is exactly one Catalyst byte; unassigned identifiers are reserved. The constants are not native C enum types.

```c
typedef CATALYST_BYTE ATHIDLIB_DISPLAY_SERVER;

#define ATHIDLIB_DISPLAY_SERVER_UNKNOWN    0x00
#define ATHIDLIB_DISPLAY_SERVER_HEADLESS   0x01
#define ATHIDLIB_DISPLAY_SERVER_WIN16      0x02
#define ATHIDLIB_DISPLAY_SERVER_WIN32      0x03
#define ATHIDLIB_DISPLAY_SERVER_TOOLBOX    0x04
#define ATHIDLIB_DISPLAY_SERVER_QUARTZ     0x05
#define ATHIDLIB_DISPLAY_SERVER_X11        0x06
#define ATHIDLIB_DISPLAY_SERVER_WAYLAND    0x07
#define ATHIDLIB_DISPLAY_SERVER_UNSUPPORTED 0xFF
```

| Constant | Value | Meaning |
| --- | --- | --- |
| `ATHIDLIB_DISPLAY_SERVER_UNKNOWN` | `0x00` | Identification indeterminate or backend unavailable. |
| `ATHIDLIB_DISPLAY_SERVER_HEADLESS` | `0x01` | No display environment indicated by Linux session hints. |
| `ATHIDLIB_DISPLAY_SERVER_WIN16` | `0x02` | 16-bit Windows graphical environment. |
| `ATHIDLIB_DISPLAY_SERVER_WIN32` | `0x03` | Win32 graphical environment. |
| `ATHIDLIB_DISPLAY_SERVER_TOOLBOX` | `0x04` | Classic Macintosh Toolbox graphical environment. |
| `ATHIDLIB_DISPLAY_SERVER_QUARTZ` | `0x05` | Darwin Quartz graphical environment. |
| `ATHIDLIB_DISPLAY_SERVER_X11` | `0x06` | X11 display protocol. |
| `ATHIDLIB_DISPLAY_SERVER_WAYLAND` | `0x07` | Wayland display protocol. |
| `ATHIDLIB_DISPLAY_SERVER_UNSUPPORTED` | `0xFF` | Identified session type outside the supported mapping. |

**C++ equivalent:** `catalyst::DISPLAY_SERVER`.

## Macros

### ATHIDLIB_API

Export/import annotation for ATHIDLIB's C ABI. On Windows, `ATHIDLIB_EXPORTS` selects `__declspec(dllexport)` and `ATHIDLIB_USE_DLL` selects `__declspec(dllimport)`; otherwise the macro is empty. Static linking and non-Windows builds use an empty annotation.

## Functions

### athid_system_get_type

```c
ATHIDLIB_SYSTEM athid_system_get_type(void);
```

Retrieve the operating system family as a byte-backed identifier. The implemented Windows, Darwin and Linux backends return their corresponding constants. The fallback backend returns `ATHIDLIB_SYSTEM_UNKNOWN`; `UNSUPPORTED` is defined for a known but unsupported family, not a value currently produced by that fallback.

**Returns:** An [ATHIDLIB_SYSTEM](#athidlib_system) value.

**C++ equivalent:** `catalyst::system_get_type`.

**See Also:** [athid_system_get_name](#athid_system_get_name)

### athid_system_get_name

```c
CATALYST_RESULT athid_system_get_name(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);
```

Retrieve the operating system name. Windows reports `Windows NT`; POSIX uses `uname().sysname`.

**Parameters:**

- `output`: Valid writable destination of `capacity` UTF-8 code units, or null when `capacity` is zero.  
- `capacity`: Destination extent in code units, including the terminator; zero for a null destination.  
- `required`: Valid writable capacity output that does not overlap the destination; receives the required code-unit count including the terminator on success or insufficient capacity, and zero on other failures.

**C++ equivalent:** `catalyst::system_get_name`.

**Context:** `0x01`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00010100` | `SUCCESS` | Size query (POSIX) | — |
| `0x00010200` | `SUCCESS` | Copy output (POSIX) | — |
| `0x90010300` | `ERROR_BUFFER_OVERFLOW`: insufficient capacity; required returned | Check capacity (POSIX) | — |
| `0x88010600` | `ERROR_NOT_FOUND`: empty native value | Measure native value (POSIX) | — |
| `0x90010700` | `ERROR_BUFFER_OVERFLOW`: required extent unrepresentable | Check extent (POSIX) | — |
| `0x83010A00` | `ERROR_MALFORMED_INPUT` | Validate UTF-8 (POSIX) | — |
| `0x83010A01` | `ERROR_MALFORMED_INPUT` | Validate UTF-8 (POSIX) | missing continuation unit 1 |
| `0x83010A02` | `ERROR_MALFORMED_INPUT` | Validate UTF-8 (POSIX) | missing continuation unit 2 |
| `0x83010A03` | `ERROR_MALFORMED_INPUT` | Validate UTF-8 (POSIX) | missing continuation unit 3 |
| `0x84011900` | `ERROR_ACCESS_DENIED` | Query uname (POSIX) | — |
| `0x86011900` | `ERROR_SYSTEM_NOT_SUPPORTED` | Query uname (POSIX) | — |
| `0x88011900` | `ERROR_NOT_FOUND` | Query uname (POSIX) | — |
| `0x89011900` | `ERROR_INTERRUPTED` | Query uname (POSIX) | — |
| `0x91011900` | `ERROR_ALLOCATION_FAILED` | Query uname (POSIX) | — |
| `0xA0011900` | `ERROR_IO_ERROR` | Query uname (POSIX) | — |
| `0x00014100` | `SUCCESS` | Size query (Windows) | — |
| `0x00014200` | `SUCCESS` | Copy output (Windows) | — |
| `0x90014300` | `ERROR_BUFFER_OVERFLOW`: insufficient capacity; required returned | Check capacity (Windows) | — |
| `0x84017100` | `ERROR_ACCESS_DENIED` | Allocate UTF-8 string | — |
| `0x86017100` | `ERROR_SYSTEM_NOT_SUPPORTED` | Allocate UTF-8 string | — |
| `0x90017100` | `ERROR_BUFFER_OVERFLOW` | Allocate UTF-8 string | — |
| `0x91017100` | `ERROR_ALLOCATION_FAILED` | Allocate UTF-8 string | — |
| `0x82017200` | `ERROR_INVALID_STATE` | Assign UTF-8 text | — |
| `0x84017200` | `ERROR_ACCESS_DENIED` | Assign UTF-8 text | — |
| `0x86017200` | `ERROR_SYSTEM_NOT_SUPPORTED` | Assign UTF-8 text | — |
| `0x90017200` | `ERROR_BUFFER_OVERFLOW` | Assign UTF-8 text | — |
| `0x91017200` | `ERROR_ALLOCATION_FAILED` | Assign UTF-8 text | — |
| `0x82017284` | `ERROR_INVALID_STATE` | Assign UTF-8 text | Other cleanup failure: `ERROR_ACCESS_DENIED` |
| `0x84017282` | `ERROR_ACCESS_DENIED` | Assign UTF-8 text | Other cleanup failure: `ERROR_INVALID_STATE` |
| `0x82017300` | `ERROR_INVALID_STATE` | Release UTF-8 string | — |
| `0x84017300` | `ERROR_ACCESS_DENIED` | Release UTF-8 string | — |
| `0x85017000` | `ERROR_NOT_IMPLEMENTED` | No native identification backend | — |

**See Also:** [athid_system_get_version](#athid_system_get_version)

### athid_system_get_version

```c
CATALYST_RESULT athid_system_get_version(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);
```

Retrieve the operating system version. Windows requires 32-bit numeric support and formats the running NT major, minor and build numbers as invariant decimal through CATCVLIB, separated by periods. POSIX uses `uname().release`.

**Parameters:**

- `output`: Valid writable destination of `capacity` UTF-8 code units, or null when `capacity` is zero.  
- `capacity`: Destination extent in code units, including the terminator; zero for a null destination.  
- `required`: Valid writable capacity output that does not overlap the destination; receives the required code-unit count including the terminator on success or insufficient capacity, and zero on other failures.

**C++ equivalent:** `catalyst::system_get_version`.

**Context:** `0x02`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00020100` | `SUCCESS` | Size query (POSIX) | — |
| `0x00020200` | `SUCCESS` | Copy output (POSIX) | — |
| `0x90020300` | `ERROR_BUFFER_OVERFLOW`: insufficient capacity; required returned | Check capacity (POSIX) | — |
| `0x88020600` | `ERROR_NOT_FOUND`: empty native value | Measure native value (POSIX) | — |
| `0x90020700` | `ERROR_BUFFER_OVERFLOW`: required extent unrepresentable | Check extent (POSIX) | — |
| `0x83020A00` | `ERROR_MALFORMED_INPUT` | Validate UTF-8 (POSIX) | — |
| `0x83020A01` | `ERROR_MALFORMED_INPUT` | Validate UTF-8 (POSIX) | missing continuation unit 1 |
| `0x83020A02` | `ERROR_MALFORMED_INPUT` | Validate UTF-8 (POSIX) | missing continuation unit 2 |
| `0x83020A03` | `ERROR_MALFORMED_INPUT` | Validate UTF-8 (POSIX) | missing continuation unit 3 |
| `0x84021900` | `ERROR_ACCESS_DENIED` | Query uname (POSIX) | — |
| `0x86021900` | `ERROR_SYSTEM_NOT_SUPPORTED` | Query uname (POSIX) | — |
| `0x88021900` | `ERROR_NOT_FOUND` | Query uname (POSIX) | — |
| `0x89021900` | `ERROR_INTERRUPTED` | Query uname (POSIX) | — |
| `0x91021900` | `ERROR_ALLOCATION_FAILED` | Query uname (POSIX) | — |
| `0xA0021900` | `ERROR_IO_ERROR` | Query uname (POSIX) | — |
| `0x00024100` | `SUCCESS` | Size query (Windows) | — |
| `0x00024200` | `SUCCESS` | Copy output (Windows) | — |
| `0x90024300` | `ERROR_BUFFER_OVERFLOW`: insufficient capacity; required returned | Check capacity (Windows) | — |
| `0x83025000` | `ERROR_MALFORMED_INPUT` | Query NT version (Windows) | — |
| `0x84025000` | `ERROR_ACCESS_DENIED` | Query NT version (Windows) | — |
| `0x86025000` | `ERROR_SYSTEM_NOT_SUPPORTED` | Query NT version (Windows) | — |
| `0x88025000` | `ERROR_NOT_FOUND` | Query NT version (Windows) | — |
| `0x89025000` | `ERROR_INTERRUPTED` | Query NT version (Windows) | — |
| `0x91025000` | `ERROR_ALLOCATION_FAILED` | Query NT version (Windows) | — |
| `0xA0025000` | `ERROR_IO_ERROR` | Query NT version (Windows) | — |
| `0xC1027700` | `FATAL_INVARIANT_VIOLATION` | Format NT version (Windows): internal conversion failed despite valid format and sufficient capacity | — |
| `0x84027100` | `ERROR_ACCESS_DENIED` | Allocate UTF-8 string | — |
| `0x86027100` | `ERROR_SYSTEM_NOT_SUPPORTED` | Allocate UTF-8 string | — |
| `0x90027100` | `ERROR_BUFFER_OVERFLOW` | Allocate UTF-8 string | — |
| `0x91027100` | `ERROR_ALLOCATION_FAILED` | Allocate UTF-8 string | — |
| `0x82027200` | `ERROR_INVALID_STATE` | Assign UTF-8 text | — |
| `0x84027200` | `ERROR_ACCESS_DENIED` | Assign UTF-8 text | — |
| `0x86027200` | `ERROR_SYSTEM_NOT_SUPPORTED` | Assign UTF-8 text | — |
| `0x90027200` | `ERROR_BUFFER_OVERFLOW` | Assign UTF-8 text | — |
| `0x91027200` | `ERROR_ALLOCATION_FAILED` | Assign UTF-8 text | — |
| `0x82027284` | `ERROR_INVALID_STATE` | Assign UTF-8 text | Other cleanup failure: `ERROR_ACCESS_DENIED` |
| `0x84027282` | `ERROR_ACCESS_DENIED` | Assign UTF-8 text | Other cleanup failure: `ERROR_INVALID_STATE` |
| `0x82027300` | `ERROR_INVALID_STATE` | Release UTF-8 string | — |
| `0x84027300` | `ERROR_ACCESS_DENIED` | Release UTF-8 string | — |
| `0x85027000` | `ERROR_NOT_IMPLEMENTED` | No native identification backend | — |

**See Also:** [athid_system_get_distribution_version](#athid_system_get_distribution_version)

### athid_system_get_distribution

```c
CATALYST_RESULT athid_system_get_distribution(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);
```

Retrieve the operating system distribution name. Windows uses `ProductName` (correcting the Windows 10 compatibility name on known Windows 11 workstation builds); macOS reports `macOS`; Linux reads `NAME` from `/etc/os-release` or `/usr/lib/os-release` if absent.

**Parameters:**

- `output`: Valid writable destination of `capacity` UTF-8 code units, or null when `capacity` is zero.  
- `capacity`: Destination extent in code units, including the terminator; zero for a null destination.  
- `required`: Valid writable capacity output that does not overlap the destination; receives the required code-unit count including the terminator on success or insufficient capacity, and zero on other failures.

**C++ equivalent:** `catalyst::system_get_distribution`.

**Context:** `0x03`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00030100` | `SUCCESS` | Size query (POSIX) | — |
| `0x00030200` | `SUCCESS` | Copy output (POSIX) | — |
| `0x90030300` | `ERROR_BUFFER_OVERFLOW`: insufficient capacity; required returned | Check capacity (POSIX) | — |
| `0x88030600` | `ERROR_NOT_FOUND`: empty native value | Measure native value (POSIX) | — |
| `0x90030700` | `ERROR_BUFFER_OVERFLOW`: required extent unrepresentable | Check extent (POSIX) | — |
| `0x83030A00` | `ERROR_MALFORMED_INPUT` | Validate UTF-8 (POSIX) | — |
| `0x83030A01` | `ERROR_MALFORMED_INPUT` | Validate UTF-8 (POSIX) | missing continuation unit 1 |
| `0x83030A02` | `ERROR_MALFORMED_INPUT` | Validate UTF-8 (POSIX) | missing continuation unit 2 |
| `0x83030A03` | `ERROR_MALFORMED_INPUT` | Validate UTF-8 (POSIX) | missing continuation unit 3 |
| `0x84031000` | `ERROR_ACCESS_DENIED` | Open distribution file (Linux) | — |
| `0x86031000` | `ERROR_SYSTEM_NOT_SUPPORTED` | Open distribution file (Linux) | — |
| `0x88031000` | `ERROR_NOT_FOUND` | Open distribution file (Linux) | — |
| `0x89031000` | `ERROR_INTERRUPTED` | Open distribution file (Linux) | — |
| `0x91031000` | `ERROR_ALLOCATION_FAILED` | Open distribution file (Linux) | — |
| `0xA0031000` | `ERROR_IO_ERROR` | Open distribution file (Linux) | — |
| `0x84031100` | `ERROR_ACCESS_DENIED` | Read distribution file (Linux) | — |
| `0x86031100` | `ERROR_SYSTEM_NOT_SUPPORTED` | Read distribution file (Linux) | — |
| `0x88031100` | `ERROR_NOT_FOUND` | Read distribution file (Linux) | — |
| `0x89031100` | `ERROR_INTERRUPTED` | Read distribution file (Linux) | — |
| `0x91031100` | `ERROR_ALLOCATION_FAILED` | Read distribution file (Linux) | — |
| `0xA0031100` | `ERROR_IO_ERROR` | Read distribution file (Linux) | — |
| `0x84031200` | `ERROR_ACCESS_DENIED` | Close distribution file (Linux) | — |
| `0x86031200` | `ERROR_SYSTEM_NOT_SUPPORTED` | Close distribution file (Linux) | — |
| `0x88031200` | `ERROR_NOT_FOUND` | Close distribution file (Linux) | — |
| `0x89031200` | `ERROR_INTERRUPTED` | Close distribution file (Linux) | — |
| `0x91031200` | `ERROR_ALLOCATION_FAILED` | Close distribution file (Linux) | — |
| `0xA0031200` | `ERROR_IO_ERROR` | Close distribution file (Linux) | — |
| `0x88031300` | `ERROR_NOT_FOUND`: distribution field absent | Resolve distribution field (Linux) | — |
| `0x90031D00` | `ERROR_BUFFER_OVERFLOW`: extent unrepresentable | Grow distribution storage (Linux) | — |
| `0x82031E00` | `ERROR_INVALID_STATE` | Allocate or grow distribution storage (Linux) | — |
| `0x90031E00` | `ERROR_BUFFER_OVERFLOW` | Allocate or grow distribution storage (Linux) | — |
| `0x91031E00` | `ERROR_ALLOCATION_FAILED` | Allocate or grow distribution storage (Linux) | — |
| `0x83032000` | `ERROR_MALFORMED_INPUT`: embedded zero | Validate distribution file (Linux) | — |
| `0x83032100` | `ERROR_MALFORMED_INPUT` | Decode distribution assignment (Linux) | — |
| `0x82032200` | `ERROR_INVALID_STATE` | Release distribution storage (Linux) | — |
| `0x00034100` | `SUCCESS` | Size query (Windows) | — |
| `0x00034200` | `SUCCESS` | Copy output (Windows) | — |
| `0x90034300` | `ERROR_BUFFER_OVERFLOW`: insufficient capacity; required returned | Check capacity (Windows) | — |
| `0x88034600` | `ERROR_NOT_FOUND`: empty native value | Measure native value (Windows) | — |
| `0x83034800` | `ERROR_MALFORMED_INPUT` | Decode native UTF-16 (Windows) | — |
| `0xC1034A00` | `FATAL_INVARIANT_VIOLATION` | Append validated scalar (Windows) | — |
| `0x83035100` | `ERROR_MALFORMED_INPUT` | Open registry key (Windows) | — |
| `0x84035100` | `ERROR_ACCESS_DENIED` | Open registry key (Windows) | — |
| `0x86035100` | `ERROR_SYSTEM_NOT_SUPPORTED` | Open registry key (Windows) | — |
| `0x88035100` | `ERROR_NOT_FOUND` | Open registry key (Windows) | — |
| `0x89035100` | `ERROR_INTERRUPTED` | Open registry key (Windows) | — |
| `0x91035100` | `ERROR_ALLOCATION_FAILED` | Open registry key (Windows) | — |
| `0xA0035100` | `ERROR_IO_ERROR` | Open registry key (Windows) | — |
| `0x83035200` | `ERROR_MALFORMED_INPUT` | Query registry size (Windows) | — |
| `0x84035200` | `ERROR_ACCESS_DENIED` | Query registry size (Windows) | — |
| `0x86035200` | `ERROR_SYSTEM_NOT_SUPPORTED` | Query registry size (Windows) | — |
| `0x88035200` | `ERROR_NOT_FOUND` | Query registry size (Windows) | — |
| `0x89035200` | `ERROR_INTERRUPTED` | Query registry size (Windows) | — |
| `0x91035200` | `ERROR_ALLOCATION_FAILED` | Query registry size (Windows) | — |
| `0xA0035200` | `ERROR_IO_ERROR` | Query registry size (Windows) | — |
| `0x83035300` | `ERROR_MALFORMED_INPUT`: invalid registry extent or type | Validate registry size/type (Windows) | — |
| `0x90035400` | `ERROR_BUFFER_OVERFLOW`: temporary extent unrepresentable | Check registry extent (Windows) | — |
| `0x90035500` | `ERROR_BUFFER_OVERFLOW` | Allocate registry storage (Windows) | — |
| `0x91035500` | `ERROR_ALLOCATION_FAILED` | Allocate registry storage (Windows) | — |
| `0x83035600` | `ERROR_MALFORMED_INPUT` | Read registry / close key (Windows) | — |
| `0x84035600` | `ERROR_ACCESS_DENIED` | Read registry / close key (Windows) | — |
| `0x86035600` | `ERROR_SYSTEM_NOT_SUPPORTED` | Read registry / close key (Windows) | — |
| `0x88035600` | `ERROR_NOT_FOUND` | Read registry / close key (Windows) | — |
| `0x89035600` | `ERROR_INTERRUPTED` | Read registry / close key (Windows) | — |
| `0x91035600` | `ERROR_ALLOCATION_FAILED` | Read registry / close key (Windows) | — |
| `0xA0035600` | `ERROR_IO_ERROR` | Read registry / close key (Windows) | — |
| `0x83035700` | `ERROR_MALFORMED_INPUT`: invalid returned registry extent or type | Validate retrieved registry value (Windows) | — |
| `0x83035F00` | `ERROR_MALFORMED_INPUT`: embedded terminator | Validate registry terminator (Windows) | — |
| `0x82036000` | `ERROR_INVALID_STATE` | Release registry storage (Windows) | — |
| `0x84037100` | `ERROR_ACCESS_DENIED` | Allocate UTF-8 string | — |
| `0x86037100` | `ERROR_SYSTEM_NOT_SUPPORTED` | Allocate UTF-8 string | — |
| `0x90037100` | `ERROR_BUFFER_OVERFLOW` | Allocate UTF-8 string | — |
| `0x91037100` | `ERROR_ALLOCATION_FAILED` | Allocate UTF-8 string | — |
| `0x82037200` | `ERROR_INVALID_STATE` | Assign UTF-8 text | — |
| `0x84037200` | `ERROR_ACCESS_DENIED` | Assign UTF-8 text | — |
| `0x86037200` | `ERROR_SYSTEM_NOT_SUPPORTED` | Assign UTF-8 text | — |
| `0x90037200` | `ERROR_BUFFER_OVERFLOW` | Assign UTF-8 text | — |
| `0x91037200` | `ERROR_ALLOCATION_FAILED` | Assign UTF-8 text | — |
| `0x82037284` | `ERROR_INVALID_STATE` | Assign UTF-8 text | Other cleanup failure: `ERROR_ACCESS_DENIED` |
| `0x84037282` | `ERROR_ACCESS_DENIED` | Assign UTF-8 text | Other cleanup failure: `ERROR_INVALID_STATE` |
| `0x82037300` | `ERROR_INVALID_STATE` | Release UTF-8 string | — |
| `0x84037300` | `ERROR_ACCESS_DENIED` | Release UTF-8 string | — |
| `0x84037400` | `ERROR_ACCESS_DENIED` | Allocate converted string (Windows) | — |
| `0x86037400` | `ERROR_SYSTEM_NOT_SUPPORTED` | Allocate converted string (Windows) | — |
| `0x90037400` | `ERROR_BUFFER_OVERFLOW` | Allocate converted string (Windows) | — |
| `0x91037400` | `ERROR_ALLOCATION_FAILED` | Allocate converted string (Windows) | — |
| `0x82037500` | `ERROR_INVALID_STATE` | Append decoded scalar (Windows) | — |
| `0x84037500` | `ERROR_ACCESS_DENIED` | Append decoded scalar (Windows) | — |
| `0x86037500` | `ERROR_SYSTEM_NOT_SUPPORTED` | Append decoded scalar (Windows) | — |
| `0x90037500` | `ERROR_BUFFER_OVERFLOW` | Append decoded scalar (Windows) | — |
| `0x91037500` | `ERROR_ALLOCATION_FAILED` | Append decoded scalar (Windows) | — |
| `0x82037584` | `ERROR_INVALID_STATE` | Append decoded scalar (Windows) | Other cleanup failure: `ERROR_ACCESS_DENIED` |
| `0x84037582` | `ERROR_ACCESS_DENIED` | Append decoded scalar (Windows) | Other cleanup failure: `ERROR_INVALID_STATE` |
| `0x82037600` | `ERROR_INVALID_STATE` | Release converted string (Windows) | — |
| `0x84037600` | `ERROR_ACCESS_DENIED` | Release converted string (Windows) | — |
| `0x85037000` | `ERROR_NOT_IMPLEMENTED` | No native identification backend | — |

**See Also:** [athid_system_get_distribution_version](#athid_system_get_distribution_version)

### athid_system_get_distribution_version

```c
CATALYST_RESULT athid_system_get_distribution_version(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);
```

Retrieve the operating system distribution version. Windows uses `DisplayVersion` with `ReleaseId` fallback; macOS uses `kern.osproductversion`; Linux reads `VERSION_ID`. A rolling distribution may omit this field.

**Parameters:**

- `output`: Valid writable destination of `capacity` UTF-8 code units, or null when `capacity` is zero.  
- `capacity`: Destination extent in code units, including the terminator; zero for a null destination.  
- `required`: Valid writable capacity output that does not overlap the destination; receives the required code-unit count including the terminator on success or insufficient capacity, and zero on other failures.

**C++ equivalent:** `catalyst::system_get_distribution_version`.

**Context:** `0x04`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00040100` | `SUCCESS` | Size query (POSIX) | — |
| `0x00040200` | `SUCCESS` | Copy output (POSIX) | — |
| `0x90040300` | `ERROR_BUFFER_OVERFLOW`: insufficient capacity; required returned | Check capacity (POSIX) | — |
| `0x88040600` | `ERROR_NOT_FOUND`: empty native value | Measure native value (POSIX) | — |
| `0x90040700` | `ERROR_BUFFER_OVERFLOW`: required extent unrepresentable | Check extent (POSIX) | — |
| `0x83040A00` | `ERROR_MALFORMED_INPUT` | Validate UTF-8 (POSIX) | — |
| `0x83040A01` | `ERROR_MALFORMED_INPUT` | Validate UTF-8 (POSIX) | missing continuation unit 1 |
| `0x83040A02` | `ERROR_MALFORMED_INPUT` | Validate UTF-8 (POSIX) | missing continuation unit 2 |
| `0x83040A03` | `ERROR_MALFORMED_INPUT` | Validate UTF-8 (POSIX) | missing continuation unit 3 |
| `0x84041000` | `ERROR_ACCESS_DENIED` | Open distribution file (Linux) | — |
| `0x86041000` | `ERROR_SYSTEM_NOT_SUPPORTED` | Open distribution file (Linux) | — |
| `0x88041000` | `ERROR_NOT_FOUND` | Open distribution file (Linux) | — |
| `0x89041000` | `ERROR_INTERRUPTED` | Open distribution file (Linux) | — |
| `0x91041000` | `ERROR_ALLOCATION_FAILED` | Open distribution file (Linux) | — |
| `0xA0041000` | `ERROR_IO_ERROR` | Open distribution file (Linux) | — |
| `0x84041100` | `ERROR_ACCESS_DENIED` | Read distribution file (Linux) | — |
| `0x86041100` | `ERROR_SYSTEM_NOT_SUPPORTED` | Read distribution file (Linux) | — |
| `0x88041100` | `ERROR_NOT_FOUND` | Read distribution file (Linux) | — |
| `0x89041100` | `ERROR_INTERRUPTED` | Read distribution file (Linux) | — |
| `0x91041100` | `ERROR_ALLOCATION_FAILED` | Read distribution file (Linux) | — |
| `0xA0041100` | `ERROR_IO_ERROR` | Read distribution file (Linux) | — |
| `0x84041200` | `ERROR_ACCESS_DENIED` | Close distribution file (Linux) | — |
| `0x86041200` | `ERROR_SYSTEM_NOT_SUPPORTED` | Close distribution file (Linux) | — |
| `0x88041200` | `ERROR_NOT_FOUND` | Close distribution file (Linux) | — |
| `0x89041200` | `ERROR_INTERRUPTED` | Close distribution file (Linux) | — |
| `0x91041200` | `ERROR_ALLOCATION_FAILED` | Close distribution file (Linux) | — |
| `0xA0041200` | `ERROR_IO_ERROR` | Close distribution file (Linux) | — |
| `0x88041300` | `ERROR_NOT_FOUND`: distribution field absent | Resolve distribution field (Linux) | — |
| `0x84041400` | `ERROR_ACCESS_DENIED` | Query product version size (macOS) | — |
| `0x86041400` | `ERROR_SYSTEM_NOT_SUPPORTED`: product version query unavailable | Query product version size (macOS) | — |
| `0x89041400` | `ERROR_INTERRUPTED` | Query product version size (macOS) | — |
| `0x91041400` | `ERROR_ALLOCATION_FAILED` | Query product version size (macOS) | — |
| `0xA0041400` | `ERROR_IO_ERROR` | Query product version size (macOS) | — |
| `0x88041500` | `ERROR_NOT_FOUND`: empty product version | Check product version size (macOS) | — |
| `0x84041600` | `ERROR_ACCESS_DENIED` | Allocate version storage (macOS) | — |
| `0x86041600` | `ERROR_SYSTEM_NOT_SUPPORTED` | Allocate version storage (macOS) | — |
| `0x90041600` | `ERROR_BUFFER_OVERFLOW` | Allocate version storage (macOS) | — |
| `0x91041600` | `ERROR_ALLOCATION_FAILED` | Allocate version storage (macOS) | — |
| `0x84041700` | `ERROR_ACCESS_DENIED` | Read product version (macOS) | — |
| `0x86041700` | `ERROR_SYSTEM_NOT_SUPPORTED` | Read product version (macOS) | — |
| `0x88041700` | `ERROR_NOT_FOUND` | Read product version (macOS) | — |
| `0x89041700` | `ERROR_INTERRUPTED` | Read product version (macOS) | — |
| `0x91041700` | `ERROR_ALLOCATION_FAILED` | Read product version (macOS) | — |
| `0xA0041700` | `ERROR_IO_ERROR` | Read product version (macOS) | — |
| `0x83041800` | `ERROR_MALFORMED_INPUT`: invalid extent or termination | Validate product version (macOS) | — |
| `0x90041D00` | `ERROR_BUFFER_OVERFLOW`: extent unrepresentable | Grow distribution storage (Linux) | — |
| `0x82041E00` | `ERROR_INVALID_STATE` | Allocate or grow distribution storage (Linux) | — |
| `0x90041E00` | `ERROR_BUFFER_OVERFLOW` | Allocate or grow distribution storage (Linux) | — |
| `0x91041E00` | `ERROR_ALLOCATION_FAILED` | Allocate or grow distribution storage (Linux) | — |
| `0x83042000` | `ERROR_MALFORMED_INPUT`: embedded zero | Validate distribution file (Linux) | — |
| `0x83042100` | `ERROR_MALFORMED_INPUT` | Decode distribution assignment (Linux) | — |
| `0x82042200` | `ERROR_INVALID_STATE` | Release distribution storage (Linux) | — |
| `0x84042300` | `ERROR_ACCESS_DENIED` | Query product version size (macOS) | — |
| `0x86042300` | `ERROR_SYSTEM_NOT_SUPPORTED` | Query product version size (macOS) | — |
| `0x89042300` | `ERROR_INTERRUPTED` | Query product version size (macOS) | — |
| `0x91042300` | `ERROR_ALLOCATION_FAILED` | Query product version size (macOS) | — |
| `0xA0042300` | `ERROR_IO_ERROR` | Query product version size (macOS) | — |
| `0x90042400` | `ERROR_BUFFER_OVERFLOW` | Check product version extent (macOS) | — |
| `0x83042600` | `ERROR_MALFORMED_INPUT`: embedded zero | Validate product version (macOS) | — |
| `0x82042700` | `ERROR_INVALID_STATE` | Release product version storage (macOS) | — |
| `0x84042700` | `ERROR_ACCESS_DENIED` | Release product version storage (macOS) | — |
| `0x00044100` | `SUCCESS` | Size query (Windows) | — |
| `0x00044200` | `SUCCESS` | Copy output (Windows) | — |
| `0x90044300` | `ERROR_BUFFER_OVERFLOW`: insufficient capacity; required returned | Check capacity (Windows) | — |
| `0x88044600` | `ERROR_NOT_FOUND`: empty native value | Measure native value (Windows) | — |
| `0x83044800` | `ERROR_MALFORMED_INPUT` | Decode native UTF-16 (Windows) | — |
| `0xC1044A00` | `FATAL_INVARIANT_VIOLATION` | Append validated scalar (Windows) | — |
| `0x83045100` | `ERROR_MALFORMED_INPUT` | Open registry key (Windows) | — |
| `0x84045100` | `ERROR_ACCESS_DENIED` | Open registry key (Windows) | — |
| `0x86045100` | `ERROR_SYSTEM_NOT_SUPPORTED` | Open registry key (Windows) | — |
| `0x88045100` | `ERROR_NOT_FOUND` | Open registry key (Windows) | — |
| `0x89045100` | `ERROR_INTERRUPTED` | Open registry key (Windows) | — |
| `0x91045100` | `ERROR_ALLOCATION_FAILED` | Open registry key (Windows) | — |
| `0xA0045100` | `ERROR_IO_ERROR` | Open registry key (Windows) | — |
| `0x83045200` | `ERROR_MALFORMED_INPUT` | Query registry size (Windows) | — |
| `0x84045200` | `ERROR_ACCESS_DENIED` | Query registry size (Windows) | — |
| `0x86045200` | `ERROR_SYSTEM_NOT_SUPPORTED` | Query registry size (Windows) | — |
| `0x88045200` | `ERROR_NOT_FOUND` | Query registry size (Windows) | — |
| `0x89045200` | `ERROR_INTERRUPTED` | Query registry size (Windows) | — |
| `0x91045200` | `ERROR_ALLOCATION_FAILED` | Query registry size (Windows) | — |
| `0xA0045200` | `ERROR_IO_ERROR` | Query registry size (Windows) | — |
| `0x83045300` | `ERROR_MALFORMED_INPUT`: invalid registry extent or type | Validate registry size/type (Windows) | — |
| `0x90045400` | `ERROR_BUFFER_OVERFLOW`: temporary extent unrepresentable | Check registry extent (Windows) | — |
| `0x90045500` | `ERROR_BUFFER_OVERFLOW` | Allocate registry storage (Windows) | — |
| `0x91045500` | `ERROR_ALLOCATION_FAILED` | Allocate registry storage (Windows) | — |
| `0x83045600` | `ERROR_MALFORMED_INPUT` | Read registry / close key (Windows) | — |
| `0x84045600` | `ERROR_ACCESS_DENIED` | Read registry / close key (Windows) | — |
| `0x86045600` | `ERROR_SYSTEM_NOT_SUPPORTED` | Read registry / close key (Windows) | — |
| `0x88045600` | `ERROR_NOT_FOUND` | Read registry / close key (Windows) | — |
| `0x89045600` | `ERROR_INTERRUPTED` | Read registry / close key (Windows) | — |
| `0x91045600` | `ERROR_ALLOCATION_FAILED` | Read registry / close key (Windows) | — |
| `0xA0045600` | `ERROR_IO_ERROR` | Read registry / close key (Windows) | — |
| `0x83045700` | `ERROR_MALFORMED_INPUT`: invalid returned registry extent or type | Validate retrieved registry value (Windows) | — |
| `0x83045F00` | `ERROR_MALFORMED_INPUT`: embedded terminator | Validate registry terminator (Windows) | — |
| `0x82046000` | `ERROR_INVALID_STATE` | Release registry storage (Windows) | — |
| `0x84047100` | `ERROR_ACCESS_DENIED` | Allocate UTF-8 string | — |
| `0x86047100` | `ERROR_SYSTEM_NOT_SUPPORTED` | Allocate UTF-8 string | — |
| `0x90047100` | `ERROR_BUFFER_OVERFLOW` | Allocate UTF-8 string | — |
| `0x91047100` | `ERROR_ALLOCATION_FAILED` | Allocate UTF-8 string | — |
| `0x82047200` | `ERROR_INVALID_STATE` | Assign UTF-8 text | — |
| `0x84047200` | `ERROR_ACCESS_DENIED` | Assign UTF-8 text | — |
| `0x86047200` | `ERROR_SYSTEM_NOT_SUPPORTED` | Assign UTF-8 text | — |
| `0x90047200` | `ERROR_BUFFER_OVERFLOW` | Assign UTF-8 text | — |
| `0x91047200` | `ERROR_ALLOCATION_FAILED` | Assign UTF-8 text | — |
| `0x82047284` | `ERROR_INVALID_STATE` | Assign UTF-8 text | Other cleanup failure: `ERROR_ACCESS_DENIED` |
| `0x84047282` | `ERROR_ACCESS_DENIED` | Assign UTF-8 text | Other cleanup failure: `ERROR_INVALID_STATE` |
| `0x82047300` | `ERROR_INVALID_STATE` | Release UTF-8 string | — |
| `0x84047300` | `ERROR_ACCESS_DENIED` | Release UTF-8 string | — |
| `0x84047400` | `ERROR_ACCESS_DENIED` | Allocate converted string (Windows) | — |
| `0x86047400` | `ERROR_SYSTEM_NOT_SUPPORTED` | Allocate converted string (Windows) | — |
| `0x90047400` | `ERROR_BUFFER_OVERFLOW` | Allocate converted string (Windows) | — |
| `0x91047400` | `ERROR_ALLOCATION_FAILED` | Allocate converted string (Windows) | — |
| `0x82047500` | `ERROR_INVALID_STATE` | Append decoded scalar (Windows) | — |
| `0x84047500` | `ERROR_ACCESS_DENIED` | Append decoded scalar (Windows) | — |
| `0x86047500` | `ERROR_SYSTEM_NOT_SUPPORTED` | Append decoded scalar (Windows) | — |
| `0x90047500` | `ERROR_BUFFER_OVERFLOW` | Append decoded scalar (Windows) | — |
| `0x91047500` | `ERROR_ALLOCATION_FAILED` | Append decoded scalar (Windows) | — |
| `0x82047584` | `ERROR_INVALID_STATE` | Append decoded scalar (Windows) | Other cleanup failure: `ERROR_ACCESS_DENIED` |
| `0x84047582` | `ERROR_ACCESS_DENIED` | Append decoded scalar (Windows) | Other cleanup failure: `ERROR_INVALID_STATE` |
| `0x82047600` | `ERROR_INVALID_STATE` | Release converted string (Windows) | — |
| `0x84047600` | `ERROR_ACCESS_DENIED` | Release converted string (Windows) | — |
| `0x85047000` | `ERROR_NOT_IMPLEMENTED` | No native identification backend | — |

**See Also:** [athid_system_get_distribution](#athid_system_get_distribution)

### athid_system_get_architecture

```c
ATHIDLIB_ARCHITECTURE athid_system_get_architecture(void);
```

Retrieve the system-reported native processor architecture, rather than the executing application's architecture. Windows uses `IsWow64Process2` when available and falls back to `GetNativeSystemInfo`. Darwin queries `hw.optional.arm64` and otherwise uses `uname`; Linux maps native machine names returned by `uname`. Emulation, compatibility personalities and the OS reporting mechanism can affect the value. Unknown or failed identification returns `UNKNOWN`; a nonempty known native identifier outside the supported mapping returns `UNSUPPORTED` (the fallback backend returns `UNKNOWN`).

**Returns:** An [ATHIDLIB_ARCHITECTURE](#athidlib_architecture) value.

**C++ equivalent:** `catalyst::system_get_architecture`.

**See Also:** [athid_system_get_type](#athid_system_get_type)

### athid_system_get_hostname

```c
CATALYST_RESULT athid_system_get_hostname(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);
```

Retrieve the system hostname. Windows retrieves the DNS hostname; POSIX retrieves the UTS node name.

**Parameters:**

- `output`: Valid writable destination of `capacity` UTF-8 code units, or null when `capacity` is zero.  
- `capacity`: Destination extent in code units, including the terminator; zero for a null destination.  
- `required`: Valid writable capacity output that does not overlap the destination; receives the required code-unit count including the terminator on success or insufficient capacity, and zero on other failures.

**C++ equivalent:** `catalyst::system_get_hostname`.

**Context:** `0x05`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00050100` | `SUCCESS` | Size query (POSIX) | — |
| `0x00050200` | `SUCCESS` | Copy output (POSIX) | — |
| `0x90050300` | `ERROR_BUFFER_OVERFLOW`: insufficient capacity; required returned | Check capacity (POSIX) | — |
| `0x88050600` | `ERROR_NOT_FOUND`: empty native value | Measure native value (POSIX) | — |
| `0x90050700` | `ERROR_BUFFER_OVERFLOW`: required extent unrepresentable | Check extent (POSIX) | — |
| `0x83050A00` | `ERROR_MALFORMED_INPUT` | Validate UTF-8 (POSIX) | — |
| `0x83050A01` | `ERROR_MALFORMED_INPUT` | Validate UTF-8 (POSIX) | missing continuation unit 1 |
| `0x83050A02` | `ERROR_MALFORMED_INPUT` | Validate UTF-8 (POSIX) | missing continuation unit 2 |
| `0x83050A03` | `ERROR_MALFORMED_INPUT` | Validate UTF-8 (POSIX) | missing continuation unit 3 |
| `0x84051900` | `ERROR_ACCESS_DENIED` | Query uname (POSIX) | — |
| `0x86051900` | `ERROR_SYSTEM_NOT_SUPPORTED` | Query uname (POSIX) | — |
| `0x88051900` | `ERROR_NOT_FOUND` | Query uname (POSIX) | — |
| `0x89051900` | `ERROR_INTERRUPTED` | Query uname (POSIX) | — |
| `0x91051900` | `ERROR_ALLOCATION_FAILED` | Query uname (POSIX) | — |
| `0xA0051900` | `ERROR_IO_ERROR` | Query uname (POSIX) | — |
| `0x00054100` | `SUCCESS` | Size query (Windows) | — |
| `0x00054200` | `SUCCESS` | Copy output (Windows) | — |
| `0x90054300` | `ERROR_BUFFER_OVERFLOW`: insufficient capacity; required returned | Check capacity (Windows) | — |
| `0x88054600` | `ERROR_NOT_FOUND`: empty native value | Measure native value (Windows) | — |
| `0x83054800` | `ERROR_MALFORMED_INPUT` | Decode native UTF-16 (Windows) | — |
| `0xC1054A00` | `FATAL_INVARIANT_VIOLATION` | Append validated scalar (Windows) | — |
| `0x83055800` | `ERROR_MALFORMED_INPUT` | Query hostname size (Windows) | — |
| `0x84055800` | `ERROR_ACCESS_DENIED` | Query hostname size (Windows) | — |
| `0x86055800` | `ERROR_SYSTEM_NOT_SUPPORTED` | Query hostname size (Windows) | — |
| `0x88055800` | `ERROR_NOT_FOUND` | Query hostname size (Windows) | — |
| `0x91055800` | `ERROR_ALLOCATION_FAILED` | Query hostname size (Windows) | — |
| `0xA0055800` | `ERROR_IO_ERROR` | Query hostname size (Windows) | — |
| `0x88055900` | `ERROR_NOT_FOUND`: empty hostname | Check hostname size (Windows) | — |
| `0x90055A00` | `ERROR_BUFFER_OVERFLOW`: temporary extent unrepresentable | Check hostname extent (Windows) | — |
| `0x90055B00` | `ERROR_BUFFER_OVERFLOW` | Allocate hostname storage (Windows) | — |
| `0x91055B00` | `ERROR_ALLOCATION_FAILED` | Allocate hostname storage (Windows) | — |
| `0x83055C00` | `ERROR_MALFORMED_INPUT` | Read hostname (Windows) | — |
| `0x84055C00` | `ERROR_ACCESS_DENIED` | Read hostname (Windows) | — |
| `0x86055C00` | `ERROR_SYSTEM_NOT_SUPPORTED` | Read hostname (Windows) | — |
| `0x88055C00` | `ERROR_NOT_FOUND` | Read hostname (Windows) | — |
| `0x89055C00` | `ERROR_INTERRUPTED` | Read hostname (Windows) | — |
| `0x91055C00` | `ERROR_ALLOCATION_FAILED` | Read hostname (Windows) | — |
| `0xA0055C00` | `ERROR_IO_ERROR` | Read hostname (Windows) | — |
| `0x82056100` | `ERROR_INVALID_STATE` | Release hostname storage (Windows) | — |
| `0x83056200` | `ERROR_MALFORMED_INPUT`: invalid extent or terminator | Validate stack hostname (Windows) | — |
| `0x83056300` | `ERROR_MALFORMED_INPUT`: invalid extent or terminator | Validate allocated hostname (Windows) | — |
| `0x83056400` | `ERROR_MALFORMED_INPUT`: embedded zero | Validate stack hostname (Windows) | — |
| `0x83056500` | `ERROR_MALFORMED_INPUT`: embedded zero | Validate allocated hostname (Windows) | — |
| `0x84057100` | `ERROR_ACCESS_DENIED` | Allocate UTF-8 string | — |
| `0x86057100` | `ERROR_SYSTEM_NOT_SUPPORTED` | Allocate UTF-8 string | — |
| `0x90057100` | `ERROR_BUFFER_OVERFLOW` | Allocate UTF-8 string | — |
| `0x91057100` | `ERROR_ALLOCATION_FAILED` | Allocate UTF-8 string | — |
| `0x82057200` | `ERROR_INVALID_STATE` | Assign UTF-8 text | — |
| `0x84057200` | `ERROR_ACCESS_DENIED` | Assign UTF-8 text | — |
| `0x86057200` | `ERROR_SYSTEM_NOT_SUPPORTED` | Assign UTF-8 text | — |
| `0x90057200` | `ERROR_BUFFER_OVERFLOW` | Assign UTF-8 text | — |
| `0x91057200` | `ERROR_ALLOCATION_FAILED` | Assign UTF-8 text | — |
| `0x82057284` | `ERROR_INVALID_STATE` | Assign UTF-8 text | Other cleanup failure: `ERROR_ACCESS_DENIED` |
| `0x84057282` | `ERROR_ACCESS_DENIED` | Assign UTF-8 text | Other cleanup failure: `ERROR_INVALID_STATE` |
| `0x82057300` | `ERROR_INVALID_STATE` | Release UTF-8 string | — |
| `0x84057300` | `ERROR_ACCESS_DENIED` | Release UTF-8 string | — |
| `0x84057400` | `ERROR_ACCESS_DENIED` | Allocate converted string (Windows) | — |
| `0x86057400` | `ERROR_SYSTEM_NOT_SUPPORTED` | Allocate converted string (Windows) | — |
| `0x90057400` | `ERROR_BUFFER_OVERFLOW` | Allocate converted string (Windows) | — |
| `0x91057400` | `ERROR_ALLOCATION_FAILED` | Allocate converted string (Windows) | — |
| `0x82057500` | `ERROR_INVALID_STATE` | Append decoded scalar (Windows) | — |
| `0x84057500` | `ERROR_ACCESS_DENIED` | Append decoded scalar (Windows) | — |
| `0x86057500` | `ERROR_SYSTEM_NOT_SUPPORTED` | Append decoded scalar (Windows) | — |
| `0x90057500` | `ERROR_BUFFER_OVERFLOW` | Append decoded scalar (Windows) | — |
| `0x91057500` | `ERROR_ALLOCATION_FAILED` | Append decoded scalar (Windows) | — |
| `0x82057584` | `ERROR_INVALID_STATE` | Append decoded scalar (Windows) | Other cleanup failure: `ERROR_ACCESS_DENIED` |
| `0x84057582` | `ERROR_ACCESS_DENIED` | Append decoded scalar (Windows) | Other cleanup failure: `ERROR_INVALID_STATE` |
| `0x82057600` | `ERROR_INVALID_STATE` | Release converted string (Windows) | — |
| `0x84057600` | `ERROR_ACCESS_DENIED` | Release converted string (Windows) | — |
| `0x85057000` | `ERROR_NOT_IMPLEMENTED` | No native identification backend | — |

**See Also:** [athid_system_get_name](#athid_system_get_name)

### athid_system_get_display_server

```c
ATHIDLIB_DISPLAY_SERVER athid_system_get_display_server(void);
```

Retrieve the system display server identifier. Win32 and Darwin targets return `WIN32` and `QUARTZ` respectively from their native platform family; they do not determine whether an interactive session is available. Linux reads the process environment with POSIX `getenv` on each invocation: a nonempty `WAYLAND_DISPLAY` or `WAYLAND_SOCKET` takes priority, followed by a nonempty `DISPLAY`. Otherwise `XDG_SESSION_TYPE` identifies `wayland` or `x11`; absent, empty or `tty` returns `HEADLESS`, `unspecified` returns `UNKNOWN`, and other valid nonempty session types return `UNSUPPORTED`; failed text processing returns `UNKNOWN`. The fallback backend returns `UNKNOWN`. `WIN16` and `TOOLBOX` are defined identifiers without native backends in the current build.

Linux detection describes advertised endpoints or session hints, not verified server availability. An XWayland endpoint may coexist with Wayland. A process without environment hints may still be able to connect to a display server. The caller must not modify the process environment concurrently with this query. No graphical library is loaded and no connection is opened.

**Returns:** An [ATHIDLIB_DISPLAY_SERVER](#athidlib_display_server) value.

**C++ equivalent:** `catalyst::system_get_display_server`.

**See Also:** [athid_system_get_type](#athid_system_get_type)
