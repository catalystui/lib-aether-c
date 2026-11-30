#include "athidlib.internal.hpp"
#include "athidlib.h"
#include "catalyst.hpp"
#include "catmmlib.h"
#include "catstlib.h"

using namespace catalyst;


/* -------------------------------------------------------------------------------------------------
 * Internal native text handling
 * ------------------------------------------------------------------------------------------------- */

CATALYST_RESULT athid_prepare_output(ATHIDLIB_FIELD field, NUINT length, UTF8W output, NUINT capacity, NUINT* required) {
    CONTEXT_CODE context = (CONTEXT_CODE) field;
#if TARGET_PLATFORM_WIN32
    const OPERATION_CODE sizeOperation = 0x41;
    const OPERATION_CODE copyOperation = 0x42;
    const OPERATION_CODE capacityOperation = 0x43;
#else
    const OPERATION_CODE sizeOperation = 0x01;
    const OPERATION_CODE copyOperation = 0x02;
    const OPERATION_CODE capacityOperation = 0x03;
#endif
    *required = length;
    if (output == 0) return RESULT(STATUS_CODE_SUCCESS, context, sizeOperation, 0);
    if (capacity < length) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, capacityOperation, 0);
    return RESULT(STATUS_CODE_SUCCESS, context, copyOperation, 0);
}

CATALYST_RESULT athid_copy_string(ATHIDLIB_FIELD field, const CATSTLIB_STRING* string, UTF8W output, NUINT capacity, NUINT* required) {
    RESULT result = athid_prepare_output(field, catst_string_size(string) + (NUINT) 1, output, capacity, required);
    if (output != 0 && status_code_is_success(result.status)) catmm_copy(output, catst_string_data(string), *required);
    return result;
}

CATALYST_RESULT athid_copy_utf8(ATHIDLIB_FIELD field, UTF8 value, UTF8W output, NUINT capacity, NUINT* required) {
    CONTEXT_CODE context = (CONTEXT_CODE) field;
#if TARGET_PLATFORM_WIN32
    const OPERATION_CODE emptyOperation = 0x44;
    const OPERATION_CODE extentOperation = 0x45;
    const OPERATION_CODE validationOperation = 0x49;
#else
    const OPERATION_CODE emptyOperation = 0x06;
    const OPERATION_CODE extentOperation = 0x07;
    const OPERATION_CODE validationOperation = 0x0A;
#endif
    if (*value == 0) return RESULT(STATUS_CODE_ERROR_NOT_FOUND, context, emptyOperation, 0);
    CATSTLIB_STRING* string = 0;
    RESULT allocated = catst_string_alloc(&string);
    if (!status_code_is_success(allocated.status)) return RESULT(allocated.status, context, 0x71, allocated.detail);
    RESULT assigned = catst_string_assign(string, value);
    RESULT result;
    if (!status_code_is_success(assigned.status)) {
        OPERATION_CODE operation = assigned.operation == 0x01 ? (assigned.status == STATUS_CODE_ERROR_BUFFER_OVERFLOW ? extentOperation : validationOperation) : (OPERATION_CODE) 0x72;
        result = RESULT(assigned.status, context, operation, assigned.detail);
    } else {
        result = athid_copy_string(field, string, output, capacity, required);
    }
    return athid_release_string(&string, result, 0x73, required);
}

static RESULT athid_cleanup_result(RESULT released, RESULT result, OPERATION_CODE operation, NUINT* required) {
    if (!status_code_is_success(released.status)) {
        BOOL shortBuffer = result.status == STATUS_CODE_ERROR_BUFFER_OVERFLOW &&
            (result.operation == 0x03 || result.operation == 0x43);
        if (status_code_is_success(result.status) || shortBuffer ||
            (released.status & STATUS_CODE_LEVEL_MASK) > (result.status & STATUS_CODE_LEVEL_MASK)) {
            *required = 0;
            return RESULT(released.status, result.context, operation, released.detail);
        }
    }
    return result;
}

CATALYST_RESULT athid_release(CATMMLIB_POINTERW memory, CATALYST_RESULT result, OPERATION_CODE operation, NUINT* required) {
    if (memory == 0) return result;
    return athid_cleanup_result(catmm_free(memory), result, operation, required);
}

CATALYST_RESULT athid_release_string(CATSTLIB_STRING** string, CATALYST_RESULT result, OPERATION_CODE operation, NUINT* required) {
    return athid_cleanup_result(catst_string_free(string), result, operation, required);
}

/* -------------------------------------------------------------------------------------------------
 * Shared native value translation
 * ------------------------------------------------------------------------------------------------- */

#if TARGET_PLATFORM_LINUX || TARGET_PLATFORM_DARWIN
/* Native byte strings use the UTF-8 code-unit representation. */
CATALYST_RESULT athid_copy(ATHIDLIB_FIELD field, const char* value, UTF8W output, NUINT capacity, NUINT* required) {
    return athid_copy_utf8(field, (UTF8) value, output, capacity, required);
}

/* Match external native identifiers, not Catalyst dispatch keys. */
BYTE athid_identify_native(const char* value, const ATHIDLIB_NATIVE_IDENTIFIER* identifiers, NUINT count, BYTE unsupported) {
    CATSTLIB_STRING* string = 0;
    RESULT allocated = catst_string_alloc(&string);
    if (!status_code_is_success(allocated.status)) return 0;
    RESULT assigned = catst_string_assign(string, (UTF8) value);
    BYTE identifier = 0;
    if (status_code_is_success(assigned.status)) {
        NUINT size = catst_string_size(string);
        UTF8 data = catst_string_data(string);
        identifier = unsupported;
        for (NUINT i = 0; i < count; ++i) {
            if (size == identifiers[i].size && catmm_equals(data, identifiers[i].text, size)) {
                identifier = identifiers[i].identifier;
                break;
            }
        }
    }
    RESULT released = catst_string_free(&string);
    return status_code_is_success(released.status) ? identifier : (BYTE) 0;
}

ATHIDLIB_ARCHITECTURE athid_architecture_from_name(const char* name) {
    static const ATHIDLIB_NATIVE_IDENTIFIER identifiers[] = {
        { "x86_64", (NUINT) (sizeof("x86_64") - 1), ATHIDLIB_ARCHITECTURE_X64 },
        { "amd64", (NUINT) (sizeof("amd64") - 1), ATHIDLIB_ARCHITECTURE_X64 },
        { "i386", (NUINT) (sizeof("i386") - 1), ATHIDLIB_ARCHITECTURE_X86 },
        { "i486", (NUINT) (sizeof("i486") - 1), ATHIDLIB_ARCHITECTURE_X86 },
        { "i586", (NUINT) (sizeof("i586") - 1), ATHIDLIB_ARCHITECTURE_X86 },
        { "i686", (NUINT) (sizeof("i686") - 1), ATHIDLIB_ARCHITECTURE_X86 },
        { "x86", (NUINT) (sizeof("x86") - 1), ATHIDLIB_ARCHITECTURE_X86 },
        { "aarch64", (NUINT) (sizeof("aarch64") - 1), ATHIDLIB_ARCHITECTURE_ARM64 },
        { "aarch64_be", (NUINT) (sizeof("aarch64_be") - 1), ATHIDLIB_ARCHITECTURE_ARM64 },
        { "arm64", (NUINT) (sizeof("arm64") - 1), ATHIDLIB_ARCHITECTURE_ARM64 },
        { "arm", (NUINT) (sizeof("arm") - 1), ATHIDLIB_ARCHITECTURE_ARM },
        { "armv5tel", (NUINT) (sizeof("armv5tel") - 1), ATHIDLIB_ARCHITECTURE_ARM },
        { "armv6l", (NUINT) (sizeof("armv6l") - 1), ATHIDLIB_ARCHITECTURE_ARM },
        { "armv7l", (NUINT) (sizeof("armv7l") - 1), ATHIDLIB_ARCHITECTURE_ARM },
        { "armv7b", (NUINT) (sizeof("armv7b") - 1), ATHIDLIB_ARCHITECTURE_ARM },
        { "armv8l", (NUINT) (sizeof("armv8l") - 1), ATHIDLIB_ARCHITECTURE_ARM },
        { "unknown", (NUINT) (sizeof("unknown") - 1), ATHIDLIB_ARCHITECTURE_UNKNOWN }
    };
    return athid_identify_native(name, identifiers, (NUINT) (sizeof(identifiers) / sizeof(identifiers[0])), ATHIDLIB_ARCHITECTURE_UNSUPPORTED);
}
#endif

/* -------------------------------------------------------------------------------------------------
 * C API :: SYSTEM IDENTIFICATION
 * ------------------------------------------------------------------------------------------------- */

static CATALYST_RESULT athid_system_get(ATHIDLIB_FIELD field, UTF8W output, NUINT capacity, NUINT* required) {
    *required = 0;
    return athid_platform_get(field, output, capacity, required);
}

CATALYST_RESULT athid_system_get_name(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required) {
    return athid_system_get(ATHIDLIB_FIELD_NAME, output, capacity, required);
}

CATALYST_RESULT athid_system_get_version(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required) {
    return athid_system_get(ATHIDLIB_FIELD_VERSION, output, capacity, required);
}

CATALYST_RESULT athid_system_get_distribution(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required) {
    return athid_system_get(ATHIDLIB_FIELD_DISTRIBUTION, output, capacity, required);
}

CATALYST_RESULT athid_system_get_distribution_version(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required) {
    return athid_system_get(ATHIDLIB_FIELD_DISTRIBUTION_VERSION, output, capacity, required);
}

CATALYST_RESULT athid_system_get_hostname(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required) {
    return athid_system_get(ATHIDLIB_FIELD_HOSTNAME, output, capacity, required);
}
