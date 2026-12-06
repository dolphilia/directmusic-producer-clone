#import <AppKit/NSPasteboard.h>

#include "fixtures.h"
#include "paste_policy.h"
#include <fileclipboard/fileclipboard.h>
#include "macos.h"  // The library's named-pasteboard fixture entry point.

typedef struct {
    fileclipboard_change_token token;
    uint64_t target;
} PasteRequest;

static fileclipboard_status start_paste(fileclipboard_context *clipboard, uint64_t target, PasteRequest *request)
{
    fileclipboard_change_token token;
    fileclipboard_status status = fileclipboard_get_change_token(clipboard, &token);
    if (status != FILECLIPBOARD_OK) return status;
    status = fileclipboard_read_start(clipboard);
    if (status == FILECLIPBOARD_OK) *request = (PasteRequest){token, target};
    return status;
}

static fileclipboard_status take_paste(fileclipboard_context *clipboard, PasteRequest request, uint64_t target,
                                      NSArray<NSString *> **paths)
{
    *paths = nil;
    fileclipboard_result *result = NULL;
    fileclipboard_status status = fileclipboard_read_take(clipboard, &result);
    if (status != FILECLIPBOARD_OK) return status;

    fileclipboard_change_token token;
    status = fileclipboard_get_change_token(clipboard, &token);
    if (status == FILECLIPBOARD_OK && token != request.token) status = FILECLIPBOARD_CHANGED;
    if (status == FILECLIPBOARD_OK && target != request.target) status = FILECLIPBOARD_CANCELLED;
    if (status == FILECLIPBOARD_OK) {
        NSMutableArray<NSString *> *copy = [NSMutableArray array];
        for (size_t i = 0; i < fileclipboard_result_count(result); ++i) {
            const char *path = fileclipboard_result_path(result, i);
            NSString *value = path ? [NSString stringWithUTF8String:path] : nil;
            if (!value.isAbsolutePath) {
                status = FILECLIPBOARD_INVALID_DATA;
                break;
            }
            [copy addObject:value];
        }
        if (status == FILECLIPBOARD_OK) *paths = [copy copy];
    }
    fileclipboard_result_free(result);
    return status;
}

static BOOL same_path(NSString *actual, NSString *expected)
{
    return [actual.precomposedStringWithCanonicalMapping isEqualToString:expected.precomposedStringWithCanonicalMapping];
}

void check_clipboard(int expected_count, char **expected)
{
    fileclipboard_context *clipboard = NULL;
    CHECK(fileclipboard_create(&clipboard) == FILECLIPBOARD_OK);
    fileclipboard_change_token token;
    CHECK(fileclipboard_get_change_token(clipboard, &token) == FILECLIPBOARD_OK);
    const fileclipboard_presence presence = fileclipboard_probe(clipboard);
    CHECK(presence == FILECLIPBOARD_PRESENCE_UNKNOWN || presence == FILECLIPBOARD_PRESENCE_NO
        || presence == FILECLIPBOARD_PRESENCE_YES);
    if (!expected_count) {
        fileclipboard_destroy(clipboard);
        puts("Clipboard: public context, change token and file availability passed.");
        return;
    }

    CHECK(presence == FILECLIPBOARD_PRESENCE_YES);
    PasteRequest request;
    NSArray<NSString *> *paths;
    CHECK(start_paste(clipboard, 1, &request) == FILECLIPBOARD_OK);
    CHECK(take_paste(clipboard, request, 1, &paths) == FILECLIPBOARD_OK);
    fileclipboard_destroy(clipboard);
    CHECK(paths.count == (NSUInteger)expected_count);
    for (int i = 0; i < expected_count; ++i) {
        NSString *wanted = [NSString stringWithUTF8String:expected[i]];
        CHECK(same_path(paths[(NSUInteger)i], wanted));
    }
    puts("Clipboard: general-pasteboard file paths and result lifetime passed.");
}

void check_clipboard_transfer(const char *scratch)
{
    NSURL *directory = make_fixture_directory(scratch, @"paste-connection-");
    NSURL *first = [directory URLByAppendingPathComponent:@"日本語 Segment.sgp"];
    NSURL *second = [directory URLByAppendingPathComponent:@"Second Segment.sgp"];
    NSURL *unsupported = [directory URLByAppendingPathComponent:@"Not a Segment.txt"];
    CHECK([@"first" writeToURL:first atomically:NO encoding:NSUTF8StringEncoding error:NULL]);
    CHECK([@"second" writeToURL:second atomically:NO encoding:NSUTF8StringEncoding error:NULL]);
    CHECK([@"unsupported" writeToURL:unsupported atomically:NO encoding:NSUTF8StringEncoding error:NULL]);

    NSPasteboard *board = [NSPasteboard pasteboardWithUniqueName];
    fileclipboard_context *clipboard = NULL;
    CHECK(board && fileclipboard_macos_create(board, &clipboard) == FILECLIPBOARD_OK);
    PasteRequest request;
    __attribute__((objc_precise_lifetime)) NSArray<NSString *> *paths;
    [board clearContents];
    CHECK([board writeObjects:@[first]]);
    CHECK(start_paste(clipboard, 10, &request) == FILECLIPBOARD_OK);
    CHECK(take_paste(clipboard, request, 10, &paths) == FILECLIPBOARD_OK);
    CHECK(paths.count == 1 && same_path(paths[0], first.path));

    [board clearContents];
    CHECK(([board writeObjects:@[first, second]]));
    CHECK(start_paste(clipboard, 10, &request) == FILECLIPBOARD_OK);
    CHECK(take_paste(clipboard, request, 11, &paths) == FILECLIPBOARD_CANCELLED && paths == nil);

    CHECK(start_paste(clipboard, 11, &request) == FILECLIPBOARD_OK);
    [board clearContents];
    CHECK([board writeObjects:@[second]]);
    CHECK(take_paste(clipboard, request, 11, &paths) == FILECLIPBOARD_CHANGED && paths == nil);

    [board clearContents];
    CHECK(([board writeObjects:@[@"text only", first, unsupported, second]]));
    CHECK(start_paste(clipboard, 11, &request) == FILECLIPBOARD_OK);
    CHECK(take_paste(clipboard, request, 11, &paths) == FILECLIPBOARD_OK);
    fileclipboard_destroy(clipboard);
    [board releaseGlobally];
    CHECK(paths.count == 3 && same_path(paths[0], first.path) && same_path(paths[1], unsupported.path)
        && same_path(paths[2], second.path));
    PasteFile actual[3];
    for (NSUInteger i = 0; i < paths.count; ++i) {
        NSNumber *regular = nil;
        NSURL *url = [NSURL fileURLWithPath:paths[i]];
        CHECK([url getResourceValue:&regular forKey:NSURLIsRegularFileKey error:NULL]);
        actual[i] = (PasteFile){paths[i].UTF8String, regular.boolValue};
    }
    const PasteContext context = {.clipboard_token = request.token, .project_generation = 1,
        .target_generation = request.target, .target_available = true};
    const PasteOffer offer = {request.token, PASTE_FILES_READY, actual, paths.count};
    PasteRequestGuard guard = {0};
    CHECK(paste_mode(context, (PasteInternal){0}, offer) == PASTE_FILES);
    const uint64_t guarded = paste_begin(&guard, context);
    CHECK(paste_finish(&guard, guarded, context, offer, actual) == 2);
    CHECK([[NSString stringWithContentsOfFile:[NSString stringWithUTF8String:actual[0].path]
        encoding:NSUTF8StringEncoding error:NULL] isEqualToString:@"first"]);
    CHECK([[NSString stringWithContentsOfFile:[NSString stringWithUTF8String:actual[1].path]
        encoding:NSUTF8StringEncoding error:NULL] isEqualToString:@"second"]);
    CHECK([NSFileManager.defaultManager removeItemAtURL:directory error:NULL]);
    puts("Clipboard transfer: named pasteboard file URLs, ordered paths, stale target and stale token passed.");
}
