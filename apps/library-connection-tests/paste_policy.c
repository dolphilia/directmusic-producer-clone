#include "paste_policy.h"

#include <string.h>

static bool supported_path(const PasteFile *file)
{
    // This fixture mirrors Main.cpp's insertProjectFilter for comparison.
    static const char *const extensions[] = {
        "sgp", "sgt", "stp", "sty", "bnp", "bnd", "dlp", "dls", "wvp", "cdp", "cdm", "aup", "spp", "cop", "tgp"
    };
    if (!file->regular_file || !file->path || file->path[0] != '/') return false;
    const char *extension = strrchr(strrchr(file->path, '/'), '.');
    if (!extension || strlen(extension + 1) != 3) return false;
    ++extension;
    char lowercase[4] = {0};
    for (size_t i = 0; i < 3; ++i) {
        const char letter = extension[i];
        lowercase[i] = letter >= 'A' && letter <= 'Z' ? letter + ('a' - 'A') : letter;
    }
    for (size_t i = 0; i < sizeof(extensions) / sizeof(*extensions); ++i)
        if (strcmp(lowercase, extensions[i]) == 0) return true;
    return false;
}

PasteMode paste_mode(PasteContext context, PasteInternal internal, PasteOffer offer)
{
    if (!context.target_available) return PASTE_DISABLED;
    if (internal.current) return internal.can_transfer ? PASTE_INTERNAL : PASTE_DISABLED;
    if (offer.token != context.clipboard_token || offer.status == PASTE_FILES_PENDING) return PASTE_CHECKING_FILES;
    if (offer.status == PASTE_FILES_READY)
        for (size_t i = 0; i < offer.count; ++i)
            if (supported_path(&offer.files[i])) return PASTE_FILES;
    return PASTE_DISABLED;
}

uint64_t paste_begin(PasteRequestGuard *guard, PasteContext context)
{
    if (guard->pending || !context.target_available || guard->last_request == UINT64_MAX) return 0;
    guard->requested = context;
    guard->pending = ++guard->last_request;
    return guard->pending;
}

void paste_cancel(PasteRequestGuard *guard) { guard->pending = 0; }

size_t paste_finish(PasteRequestGuard *guard, uint64_t request, PasteContext live, PasteOffer offer,
                    PasteFile *files)
{
    if (!request || request != guard->pending) return 0;
    const PasteContext original = guard->requested;
    if (!live.target_available || original.clipboard_token != live.clipboard_token ||
        original.project_generation != live.project_generation || original.target_generation != live.target_generation ||
        original.internal_generation != live.internal_generation || offer.token != original.clipboard_token) {
        paste_cancel(guard);
        return 0;
    }
    if (offer.status == PASTE_FILES_PENDING) return 0;
    paste_cancel(guard);
    if (offer.status != PASTE_FILES_READY) return 0;
    size_t count = 0;
    for (size_t i = 0; i < offer.count; ++i)
        if (supported_path(&offer.files[i])) files[count++] = offer.files[i];
    return count;
}
