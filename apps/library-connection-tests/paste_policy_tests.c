#include "check.h"
#include "paste_policy.h"

#include <string.h>

static const PasteContext original = {14, 20, 30, 40, true};
static const PasteInternal no_internal = {false, false};
static const PasteFile mixed[] = {
    {"/test/Unsupported.txt", true}, {"/test/日本語 Segment.SGP", true}, {"/test/folder.stp", false},
    {"/test/Second Segment.sgp", true}, {"/unsupported.sgp/missing", true}, {"relative.sgp", true}
};

static void check_menu(void)
{
    PasteContext context = original;
    PasteOffer offer = {context.clipboard_token, PASTE_FILES_PENDING, NULL, 0};
    CHECK(paste_mode(context, no_internal, offer) == PASTE_CHECKING_FILES);
    offer.status = PASTE_FILES_READY;
    offer.files = mixed;
    offer.count = 1;
    CHECK(paste_mode(context, no_internal, offer) == PASTE_DISABLED);
    offer.count = sizeof(mixed) / sizeof(*mixed);
    CHECK(paste_mode(context, no_internal, offer) == PASTE_FILES);
    CHECK(paste_mode(context, (PasteInternal){true, true}, offer) == PASTE_INTERNAL);
    CHECK(paste_mode(context, (PasteInternal){true, false}, offer) == PASTE_DISABLED);
    CHECK(paste_mode(context, (PasteInternal){false, true}, offer) == PASTE_FILES);
    ++context.clipboard_token;
    CHECK(paste_mode(context, no_internal, offer) == PASTE_CHECKING_FILES);
    context.target_available = false;
    CHECK(paste_mode(context, (PasteInternal){true, true}, offer) == PASTE_DISABLED);
    CHECK(paste_begin(&(PasteRequestGuard){0}, context) == 0);
}

static void check_delivery(void)
{
    PasteRequestGuard guard = {0};
    PasteFile selected[sizeof(mixed) / sizeof(*mixed)];
    PasteOffer waiting = {original.clipboard_token, PASTE_FILES_PENDING, NULL, 0};
    PasteOffer ready = {original.clipboard_token, PASTE_FILES_READY, mixed, sizeof(mixed) / sizeof(*mixed)};

    uint64_t request = paste_begin(&guard, original);
    CHECK(request && paste_begin(&guard, original) == 0);
    CHECK(paste_finish(&guard, request, original, waiting, selected) == 0 && guard.pending == request);
    CHECK(paste_finish(&guard, request, original, ready, selected) == 2 && guard.pending == 0);
    CHECK(strcmp(selected[0].path, mixed[1].path) == 0 && strcmp(selected[1].path, mixed[3].path) == 0);
    CHECK(paste_finish(&guard, request, original, ready, selected) == 0);

    const PasteContext outdated[] = {
        {15, 20, 30, 40, true}, {14, 21, 30, 40, true}, {14, 20, 31, 40, true},
        {14, 20, 30, 41, true}, {14, 20, 30, 40, false}
    };
    for (size_t i = 0; i < sizeof(outdated) / sizeof(*outdated); ++i) {
        request = paste_begin(&guard, original);
        CHECK(paste_finish(&guard, request, outdated[i], waiting, selected) == 0 && !guard.pending);
        const uint64_t retry = paste_begin(&guard, original);
        CHECK(retry != request);
        CHECK(paste_finish(&guard, request, original, ready, selected) == 0 && guard.pending == retry);
        CHECK(paste_finish(&guard, retry, original, ready, selected) == 2);
    }

    request = paste_begin(&guard, original);
    paste_cancel(&guard);
    const uint64_t retry = paste_begin(&guard, original);
    CHECK(paste_finish(&guard, request, original, ready, selected) == 0 && guard.pending == retry);
    const PasteOffer failed = {original.clipboard_token, PASTE_FILES_FAILED, NULL, 0};
    CHECK(paste_finish(&guard, retry, original, failed, selected) == 0 && !guard.pending);
}

int main(void)
{
    check_menu();
    check_delivery();
    puts("File paste policy: supported paths, internal priority, pending and invalidated replies passed.");
    return EXIT_SUCCESS;
}
