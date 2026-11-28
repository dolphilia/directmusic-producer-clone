#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ProducerReferencePathKind {
    PRODUCER_REFERENCE_PATH_INVALID,
    PRODUCER_REFERENCE_PATH_RELATIVE,
    PRODUCER_REFERENCE_PATH_NATIVE_ABSOLUTE,
    PRODUCER_REFERENCE_PATH_WINDOWS_ABSOLUTE
} ProducerReferencePathKind;

/* Classify a stored filename and convert backslashes to POSIX separators.
   An empty filename or an embedded NUL is invalid. */
ProducerReferencePathKind producer_reference_path_normalize(char *filename, size_t size);

/* Compute a stored relative filename from POSIX paths. Both inputs are
   NUL-terminated. The result uses backslash separators. Return the size
   including NUL, or zero when no relative filename is representable.
   The output is written only if capacity is sufficient. */
size_t producer_reference_path_relative(const char *target, const char *base,
    char *output, size_t capacity);

#ifdef __cplusplus
}
#endif
