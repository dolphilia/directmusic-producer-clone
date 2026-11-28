#define _POSIX_C_SOURCE 200809L

#include <producer/formats/atomic_file.h>

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

static const ProducerAtomicFileResult ok = {PRODUCER_ATOMIC_FILE_OK, NULL, 0};
static const ProducerAtomicFileResult closed = {
    PRODUCER_ATOMIC_FILE_INVALID_STATE, "Output is closed", 0};

static ProducerAtomicFileResult system_error(const char *message)
{
    return (ProducerAtomicFileResult){PRODUCER_ATOMIC_FILE_SYSTEM_ERROR, message, errno};
}

ProducerAtomicFileResult producer_atomic_file_open(ProducerAtomicFile *file,
    char *staged_path, const char *destination)
{
    *file = (ProducerAtomicFile){.destination = destination, .descriptor = mkstemp(staged_path)};
    if (file->descriptor < 0) return system_error("Create temporary output");
    file->staged_path = staged_path;
    return ok;
}

void producer_atomic_file_dispose(ProducerAtomicFile *file)
{
    if (file->descriptor >= 0) close(file->descriptor);
    if (file->staged_path) unlink(file->staged_path);
    file->descriptor = -1;
    file->staged_path = NULL;
    file->sealed = false;
}

static ProducerAtomicFileResult write_bytes(int descriptor, const uint8_t *bytes,
    size_t size, bool rewrite)
{
    off_t offset = 0;
    while (size) {
        const ssize_t written = rewrite ? pwrite(descriptor, bytes, size, offset)
                                        : write(descriptor, bytes, size);
        if (written < 0 && errno == EINTR) continue;
        if (written < 0) return system_error(rewrite ? "Rewrite output prefix" : "Write output");
        if (written == 0) {
            const char *message = rewrite ? "Incomplete output prefix write" : "Incomplete output write";
            return (ProducerAtomicFileResult){PRODUCER_ATOMIC_FILE_INCOMPLETE_WRITE, message, 0};
        }
        if (rewrite) offset += written;
        bytes += written;
        size -= (size_t)written;
    }
    return ok;
}

ProducerAtomicFileResult producer_atomic_file_append(ProducerAtomicFile *file,
    const uint8_t *bytes, size_t size)
{
    if (file->descriptor < 0) return closed;
    return write_bytes(file->descriptor, bytes, size, false);
}

ProducerAtomicFileResult producer_atomic_file_rewrite_prefix(ProducerAtomicFile *file,
    const uint8_t *bytes, size_t size)
{
    if (file->descriptor < 0) return closed;
    const off_t end = lseek(file->descriptor, 0, SEEK_CUR);
    if (end < 0) return system_error("Read output position");
    if (size > (uintmax_t)end)
        return (ProducerAtomicFileResult){PRODUCER_ATOMIC_FILE_INVALID_STATE,
            "Output prefix exceeds the written data", 0};
    return write_bytes(file->descriptor, bytes, size, true);
}

ProducerAtomicFileResult producer_atomic_file_seal(ProducerAtomicFile *file)
{
    if (file->descriptor < 0) return closed;
    while (fsync(file->descriptor) != 0)
        if (errno != EINTR) return system_error("Flush output");
    const int result = close(file->descriptor);
    file->descriptor = -1;
    if (result != 0) return system_error("Close output");
    file->sealed = true;
    return ok;
}

ProducerAtomicFileResult producer_atomic_file_publish(ProducerAtomicFile *file, bool replace)
{
    if (!file->sealed || !file->staged_path)
        return (ProducerAtomicFileResult){PRODUCER_ATOMIC_FILE_INVALID_STATE,
            "No sealed output to publish", 0};
    if (!replace) {
        if (link(file->staged_path, file->destination) != 0) return system_error("Publish");
        return ok;
    }
    if (rename(file->staged_path, file->destination) != 0) return system_error("Replace output");
    file->staged_path = NULL;
    return ok;
}

void producer_atomic_file_rollback_new(const ProducerAtomicFile *file)
{
    struct stat staged, published;
    if (file->staged_path && lstat(file->staged_path, &staged) == 0 &&
        lstat(file->destination, &published) == 0 &&
        staged.st_dev == published.st_dev && staged.st_ino == published.st_ino)
        unlink(file->destination);
}
