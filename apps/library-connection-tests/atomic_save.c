#define _DARWIN_C_SOURCE

#include "check.h"

#include <atomicwrite/atomicwrite.h>
#include <limits.h>
#include <string.h>
#include <unistd.h>

static void check_status(atomicwrite_result result, atomicwrite_status expected)
{
    if (result.status != expected) {
        fprintf(stderr, "atomicwrite returned %d (OS error %d), expected %d\n",
            result.status, result.os_error, expected);
        exit(EXIT_FAILURE);
    }
}

static void check_file(const char *path, const char *expected, size_t size)
{
    char bytes[64];
    CHECK(size < sizeof(bytes));
    FILE *stream = fopen(path, "rb");
    CHECK(stream);
    CHECK(fread(bytes, 1, sizeof(bytes), stream) == size && feof(stream) && !ferror(stream));
    CHECK(memcmp(bytes, expected, size) == 0);
    CHECK(fclose(stream) == 0);
}

int main(int argc, char **argv)
{
    CHECK(argc == 2 && argv[1][0] == '/');
    char folder[PATH_MAX];
    const int folder_length = snprintf(folder, sizeof(folder), "%s/producer-save-XXXXXX", argv[1]);
    CHECK(folder_length > 0 && (size_t)folder_length < sizeof(folder));
    CHECK(mkdtemp(folder));
    char path[PATH_MAX];
    const int file_length = snprintf(path, sizeof(path), "%s/テスト Segment.sgp", folder);
    CHECK(file_length > 0 && (size_t)file_length < sizeof(path));

    // Streaming RIFF fixture with a placeholder size and one opaque chunk.
    const char original[] = "RIFF\x04\0\0\0DMSG";
    const char header[] = "RIFF\0\0\0\0DMSG";
    const char chunk[] = "name\x04\0\0\0Test";
    const char serialized[] = "RIFF\x10\0\0\0DMSGname\x04\0\0\0Test";

    atomicwrite_handle *save = NULL;
    check_status(atomicwrite_begin(path, ATOMICWRITE_CREATE_NEW, &save), ATOMICWRITE_OK);
    check_status(atomicwrite_append(save, original, sizeof(original) - 1), ATOMICWRITE_OK);
    CHECK(access(path, F_OK) != 0);
    check_status(atomicwrite_commit(save), ATOMICWRITE_OK);
    check_status(atomicwrite_free(save), ATOMICWRITE_OK);
    check_file(path, original, sizeof(original) - 1);

    check_status(atomicwrite_begin(path, ATOMICWRITE_REPLACE, &save), ATOMICWRITE_OK);
    check_status(atomicwrite_append(save, header, sizeof(header) - 1), ATOMICWRITE_OK);
    check_status(atomicwrite_append(save, chunk, sizeof(chunk) - 1), ATOMICWRITE_OK);
    check_status(atomicwrite_rewrite_prefix(save, serialized, sizeof(header) - 1), ATOMICWRITE_OK);
    check_file(path, original, sizeof(original) - 1);
    check_status(atomicwrite_commit(save), ATOMICWRITE_OK);
    check_status(atomicwrite_free(save), ATOMICWRITE_OK);
    check_file(path, serialized, sizeof(serialized) - 1);

    check_status(atomicwrite_begin(path, ATOMICWRITE_REPLACE, &save), ATOMICWRITE_OK);
    check_status(atomicwrite_append(save, original, sizeof(original) - 1), ATOMICWRITE_OK);
    check_status(atomicwrite_cancel(save), ATOMICWRITE_OK);
    check_status(atomicwrite_free(save), ATOMICWRITE_OK);
    check_file(path, serialized, sizeof(serialized) - 1);

    check_status(atomicwrite_begin(path, ATOMICWRITE_CREATE_NEW, &save), ATOMICWRITE_OK);
    check_status(atomicwrite_append(save, original, sizeof(original) - 1), ATOMICWRITE_OK);
    check_status(atomicwrite_commit(save), ATOMICWRITE_CONFLICT);
    check_status(atomicwrite_free(save), ATOMICWRITE_OK);
    check_file(path, serialized, sizeof(serialized) - 1);

    CHECK(unlink(path) == 0);
    CHECK(rmdir(folder) == 0);
    puts("Atomic save: create, streamed replace, cancel, conflict and cleanup passed.");
    return EXIT_SUCCESS;
}
