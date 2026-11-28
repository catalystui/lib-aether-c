# ATHRSLIB

Native system resource inventory.

**Headers:** `athrslib.h`, `athrslib.hpp`  
**Namespace:** `catalyst::resource`  
**Library:** `athrs`  
**Dependencies:** Catalyst Core foundational definitions.

## Usage Notes

Windows, Darwin and Linux expose system-level processor and memory properties. They describe the operating system's native view, not application affinity, container limits, available memory, or memory allocation. All output slots must be writable; every failure sets the output to zero. The physical memory query requires `CATALYST_SUPPORTS_64BIT`. No wider value is emulated. Linux uses POSIX `sysconf` and Linux `sysinfo`; Darwin uses `sysconf` and `sysctlbyname`; Windows uses Kernel32 system APIs.

## Functions

| Function | Description |
| --- | --- |
| [athrs_system_get_processor_count](#athrs_system_get_processor_count) | Online logical processors. |
| [athrs_system_get_page_size](#athrs_system_get_page_size) | Native base page size in bytes. |
| [athrs_system_get_physical_memory](#athrs_system_get_physical_memory) | System-reported total physical memory in bytes. |

### athrs_system_get_processor_count

Retrieve the system's online logical processor count. Windows queries all active processor groups where supported; on older Windows it uses GetNativeSystemInfo.

```c
CATALYST_RESULT athrs_system_get_processor_count(CATALYST_NUINT* count);
```

**Parameters:**  
`count` — Writable output slot; zero on failure.

**Context:** `0x01`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0xSS010100` | Native failure or SYSTEM_NOT_SUPPORTED | POSIX sysconf | — |
| `0x83010200` | MALFORMED_INPUT | Nonpositive native value | — |
| `0x90010300` | BUFFER_OVERFLOW | Native value exceeds output type | — |
| `0x00010400` | SUCCESS | POSIX value retrieved | — |
| `0xSS014100` | Native failure | Windows kernel module lookup | — |
| `0xSS014200` | Native failure | Windows active processor count | — |
| `0x83014300` | MALFORMED_INPUT | Windows legacy count is zero | — |
| `0x90014400` | BUFFER_OVERFLOW | Windows count exceeds output type | — |
| `0x00014500` | SUCCESS | Windows count retrieved | — |

### athrs_system_get_page_size

Retrieve the base virtual memory page size in bytes; not the allocation granularity or large-page size.

```c
CATALYST_RESULT athrs_system_get_page_size(CATALYST_NUINT* size);
```

**Parameters:**  
`size` — Writable output slot; zero on failure.

**Context:** `0x02`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0xSS020100` | Native failure or SYSTEM_NOT_SUPPORTED | POSIX sysconf | — |
| `0x83020200` | MALFORMED_INPUT | Nonpositive native value | — |
| `0x90020300` | BUFFER_OVERFLOW | Native value exceeds output type | — |
| `0x00020400` | SUCCESS | POSIX value retrieved | — |
| `0x83024100` | MALFORMED_INPUT | Windows page size is zero | — |
| `0x90024200` | BUFFER_OVERFLOW | Windows page size exceeds output type | — |
| `0x00024300` | SUCCESS | Windows page size retrieved | — |

### athrs_system_get_physical_memory

Retrieve total physical memory in bytes as reported by the operating system. Linux multiplies the reported RAM units by their byte size, Darwin uses hw.memsize, and Windows uses GlobalMemoryStatusEx. This is not necessarily installed DIMM capacity or memory available to an application.

<span data-heading-badge="CATALYST_SUPPORTS_64BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_64BIT to be 1"></span>

```c
CATALYST_RESULT athrs_system_get_physical_memory(CATALYST_ULONG* size);
```

**Parameters:**  
`size` — Writable output slot; zero on failure.

**Context:** `0x03`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0xSS030100` | Native failure | POSIX native memory query | — |
| `0xSS034100` | Native failure | Windows native memory query | — |
| `0x83030200` | MALFORMED_INPUT | Invalid POSIX native extent or zero memory | — |
| `0x83034200` | MALFORMED_INPUT | Windows reports zero memory | — |
| `0x90030300` | BUFFER_OVERFLOW | Linux byte count exceeds 64 bits | — |
| `0x00030400` | SUCCESS | POSIX memory retrieved | — |
| `0x00034400` | SUCCESS | Windows memory retrieved | — |

