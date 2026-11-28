#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ProducerAtomicFileStatus {
    PRODUCER_ATOMIC_FILE_OK,
    PRODUCER_ATOMIC_FILE_INVALID_STATE,
    PRODUCER_ATOMIC_FILE_INCOMPLETE_WRITE,
    PRODUCER_ATOMIC_FILE_SYSTEM_ERROR
} ProducerAtomicFileStatus;

typedef struct ProducerAtomicFileResult {
    ProducerAtomicFileStatus status;
    const char *message;
    int system_error;
} ProducerAtomicFileResult;

typedef struct ProducerAtomicFile {
    char *staged_path;
    const char *destination;
    int descriptor;
    bool sealed;
} ProducerAtomicFile;

/* Initialize a new output. Both paths remain valid through dispose.
   staged_path is a writable mkstemp template in the destination directory. */
ProducerAtomicFileResult producer_atomic_file_open(ProducerAtomicFile *file,
    char *staged_path, const char *destination);
void producer_atomic_file_dispose(ProducerAtomicFile *file);

ProducerAtomicFileResult producer_atomic_file_append(ProducerAtomicFile *file,
    const uint8_t *bytes, size_t size);
ProducerAtomicFileResult producer_atomic_file_rewrite_prefix(ProducerAtomicFile *file,
    const uint8_t *bytes, size_t size);
ProducerAtomicFileResult producer_atomic_file_seal(ProducerAtomicFile *file);
/* With replace=false, retain the staged link so the publication can be
   rolled back if it still refers to the same inode. */
ProducerAtomicFileResult producer_atomic_file_publish(ProducerAtomicFile *file, bool replace);
void producer_atomic_file_rollback_new(const ProducerAtomicFile *file);

#ifdef __cplusplus
}
#endif
