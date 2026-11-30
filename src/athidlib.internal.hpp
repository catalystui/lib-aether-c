#ifndef ATHIDLIB_INTERNAL_HPP
#define ATHIDLIB_INTERNAL_HPP
#include "athidlib.h"
#include "catmmlib.h"
#include "catstlib.h"

typedef CATALYST_BYTE ATHIDLIB_FIELD;

#define ATHIDLIB_FIELD_NAME                 0x01
#define ATHIDLIB_FIELD_VERSION              0x02
#define ATHIDLIB_FIELD_DISTRIBUTION         0x03
#define ATHIDLIB_FIELD_DISTRIBUTION_VERSION 0x04
#define ATHIDLIB_FIELD_HOSTNAME             0x05

/* Public output preconditions hold; required initially contains zero. */
CATALYST_RESULT athid_platform_get(ATHIDLIB_FIELD field, CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);

/* Readable terminated native byte string, separate from destination; validate UTF-8. */
CATALYST_RESULT athid_copy_utf8(ATHIDLIB_FIELD field, CATALYST_UTF8 value, CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);

/* Copy a validated nonempty owned string into caller storage. */
CATALYST_RESULT athid_copy_string(ATHIDLIB_FIELD field, const CATSTLIB_STRING* string, CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);

/* Release an owned temporary string, applying the same cleanup policy as native storage. */
CATALYST_RESULT athid_release_string(CATSTLIB_STRING** string, CATALYST_RESULT result, CATALYST_OPERATION_CODE operation, CATALYST_NUINT* required);

/* Return the size/capacity outcome for an already validated nonempty value.
 * Length includes the terminator. A successful non-null query still needs a copy. */
CATALYST_RESULT athid_prepare_output(ATHIDLIB_FIELD field, CATALYST_NUINT length, CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);

/* Release temporary Core storage; retain an earlier fatal or more severe failure.
 * A cleanup failure supersedes success or insufficient destination capacity. */
CATALYST_RESULT athid_release(CATMMLIB_POINTERW memory, CATALYST_RESULT result, CATALYST_OPERATION_CODE operation, CATALYST_NUINT* required);

#if TARGET_PLATFORM_LINUX || TARGET_PLATFORM_DARWIN
/* Translate readable, terminated native values without performing OS calls. */
CATALYST_RESULT athid_copy(ATHIDLIB_FIELD field, const char* value, CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);
typedef struct ATHIDLIB_NATIVE_IDENTIFIER {
    const char* text;
    CATALYST_NUINT size;
    CATALYST_BYTE identifier;
} ATHIDLIB_NATIVE_IDENTIFIER;

/* Translate a terminated native value using fixed literal extents; failed processing returns zero. */
CATALYST_BYTE athid_identify_native(const char* value, const ATHIDLIB_NATIVE_IDENTIFIER* identifiers, CATALYST_NUINT count, CATALYST_BYTE unsupported);
ATHIDLIB_ARCHITECTURE athid_architecture_from_name(const char* name);
#endif

#endif /* ATHIDLIB_INTERNAL_HPP */
