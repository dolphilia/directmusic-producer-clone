#ifndef CONNECTION_PASTE_POLICY_H
#define CONNECTION_PASTE_POLICY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t clipboard_token;
    uint64_t project_generation;
    uint64_t target_generation;
    uint64_t internal_generation;
    bool target_available;
} PasteContext;

typedef struct {
    const char *path;
    bool regular_file;
} PasteFile;

typedef enum { PASTE_FILES_PENDING, PASTE_FILES_READY, PASTE_FILES_FAILED } PasteRead;
typedef enum { PASTE_DISABLED, PASTE_CHECKING_FILES, PASTE_INTERNAL, PASTE_FILES } PasteMode;

typedef struct {
    bool current;
    bool can_transfer;
} PasteInternal;

typedef struct {
    uint64_t token;
    PasteRead status;
    const PasteFile *files;
    size_t count;
} PasteOffer;

typedef struct {
    PasteContext requested;
    uint64_t last_request, pending;
} PasteRequestGuard;

/* Test host generations advance whenever the project, target or internal clipboard changes. */
PasteMode paste_mode(PasteContext context, PasteInternal internal, PasteOffer offer);
uint64_t paste_begin(PasteRequestGuard *guard, PasteContext context);
void paste_cancel(PasteRequestGuard *guard);
/* Copies eligible paths in order once. The output has room for offer.count entries
   and may alias the input array. Paths remain borrowed from the offer. */
size_t paste_finish(PasteRequestGuard *guard, uint64_t request, PasteContext live, PasteOffer offer,
                    PasteFile *files);

#endif
