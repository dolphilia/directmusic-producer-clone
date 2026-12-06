#import <AppKit/AppKit.h>

#include "fixtures.h"
#include <atomicwrite/atomicwrite.h>
#include <filedialogbridge/macos.h>
#include <windowhost/macos.h>

@interface PanelResult : NSObject
@property(nonatomic) unsigned calls;
@property(nonatomic) filedialogbridge_status status;
@property(nonatomic, copy) NSString *path;
@end

@implementation PanelResult
@end

static void panel_completed(filedialogbridge_request *request, const filedialogbridge_result *result, void *userdata)
{
    PanelResult *outcome = (__bridge PanelResult *)userdata;
    CHECK(NSThread.isMainThread && outcome.calls == 0);
    outcome.status = result->status;
    if (result->status == FILEDIALOGBRIDGE_SELECTED) {
        CHECK(result->error == FILEDIALOGBRIDGE_OK && result->path_count == 1 && result->paths);
        outcome.path = [NSString stringWithUTF8String:result->paths[0]];
        CHECK(outcome.path.isAbsolutePath);
    } else {
        CHECK(result->path_count == 0 && result->paths == NULL);
        if (result->status == FILEDIALOGBRIDGE_FAILED)
            fprintf(stderr, "File dialog failed: %s\n", filedialogbridge_error_message(result->error));
    }
    CHECK(filedialogbridge_destroy(request) == FILEDIALOGBRIDGE_OK);
    ++outcome.calls;
}

static filedialogbridge_request *start_panel(NSWindow *parent, NSURL *directory, bool save, PanelResult *outcome)
{
    const char *extensions[] = {"sgp"};
    const filedialogbridge_options options = {.kind = save ? FILEDIALOGBRIDGE_SAVE : FILEDIALOGBRIDGE_OPEN,
        .title = save ? "Save the test output in this folder" : "Open 日本語 Input.sgp",
        .initial_directory = directory.fileSystemRepresentation,
        .default_filename = save ? "日本語 Output.sgp" : NULL,
        .extensions = extensions, .extension_count = 1};
    filedialogbridge_request *request = NULL;
    CHECK(filedialogbridge_macos_start(parent, &options, panel_completed, (__bridge void *)outcome, &request)
        == FILEDIALOGBRIDGE_OK);
    CHECK(request && outcome.calls == 0);
    return request;
}

static bool wait_for_panel(PanelResult *outcome, filedialogbridge_request *request, bool interactive)
{
    const NSTimeInterval deadline = NSProcessInfo.processInfo.systemUptime + (interactive ? 90 : 3);
    if (interactive && !outcome.calls) {
        NSTimer *timer = [NSTimer timerWithTimeInterval:0.05 repeats:YES block:^(NSTimer *tick) {
            if (!outcome.calls && NSProcessInfo.processInfo.systemUptime < deadline) return;
            [tick invalidate];
            [NSApp stop:nil];
            // Wake AppKit's event loop after stopping it from the timer callback.
            [NSApp postEvent:[NSEvent otherEventWithType:NSEventTypeApplicationDefined location:NSZeroPoint
                modifierFlags:0 timestamp:0 windowNumber:0 context:nil subtype:0 data1:0 data2:0] atStart:YES];
        }];
        [NSRunLoop.mainRunLoop addTimer:timer forMode:NSRunLoopCommonModes];
        [NSApp run];
        [timer invalidate];
    } else {
        while (!outcome.calls && NSProcessInfo.processInfo.systemUptime < deadline) {
            @autoreleasepool { CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.01, false); }
        }
    }
    if (!outcome.calls) {
        filedialogbridge_destroy(request);
        fputs("File dialog timed out.\n", stderr);
        return false;
    }
    CHECK(outcome.calls == 1);
    return true;
}

static bool selected_fixture(PanelResult *outcome, NSURL *expected)
{
    if (outcome.status != FILEDIALOGBRIDGE_SELECTED) return false;
    NSString *path = outcome.path.stringByResolvingSymlinksInPath.precomposedStringWithCanonicalMapping;
    NSString *target = expected.path.stringByResolvingSymlinksInPath.precomposedStringWithCanonicalMapping;
    CHECK([path isEqualToString:target]);
    return true;
}

static bool save_selected(PanelResult *outcome, NSURL *destination, NSData *data)
{
    if (!selected_fixture(outcome, destination)) return false;
    atomicwrite_handle *file = NULL;
    CHECK(atomicwrite_begin(outcome.path.fileSystemRepresentation, ATOMICWRITE_CREATE_NEW, &file).status == ATOMICWRITE_OK);
    const atomicwrite_result wrote = atomicwrite_append(file, data.bytes, data.length);
    const atomicwrite_result committed = wrote.status == ATOMICWRITE_OK ? atomicwrite_commit(file) : wrote;
    const atomicwrite_result freed = atomicwrite_free(file);
    CHECK(committed.status == ATOMICWRITE_OK && freed.status == ATOMICWRITE_OK);
    return true;
}

int check_dialog_transfer(const char *scratch, bool interactive, bool select_files)
{
    if (interactive) {
        CHECK(NSApp.activationPolicy == NSApplicationActivationPolicyRegular
            || [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular]);
    }
    NSURL *directory = make_fixture_directory(scratch, @"dialog-connection-");
    NSURL *input = [directory URLByAppendingPathComponent:@"日本語 Input.sgp"];
    NSURL *output = [directory URLByAppendingPathComponent:@"日本語 Output.sgp"];
    static const char riff[] = "RIFF\x04\0\0\0DMSG";
    NSData *fixture = [NSData dataWithBytes:riff length:sizeof(riff) - 1];
    CHECK([fixture writeToURL:input options:0 error:NULL]);

    wh_context *host = NULL;
    wh_window *window = NULL;
    const wh_window_options options = {"Open and Save connection test", 500, 270, NULL, NULL, NULL};
    CHECK(wh_context_create(&host) == WH_OK);
    CHECK(wh_window_create(host, &options, &window) == WH_OK);
    NSWindow *parent = wh_macos_window(window);
    parent.alphaValue = interactive ? 1 : 0;
    [parent center];
    CHECK(wh_window_set_shown(window, true) == WH_OK && parent.visible);

    int outcome = EXIT_SUCCESS;
    if (select_files) {
        if (interactive) {
            [NSApp activate];
            CHECK(wh_window_request_focus(window) == WH_OK);
            printf("Fixture directory: %s\n", directory.fileSystemRepresentation);
            fflush(stdout);
        }
        PanelResult *opened = [PanelResult new];
        filedialogbridge_request *request = start_panel(parent, directory, false, opened);
        if (!wait_for_panel(opened, request, interactive)) {
            outcome = EXIT_FAILURE;
        } else if (selected_fixture(opened, input)) {
            NSData *data = [NSData dataWithContentsOfFile:opened.path];
            CHECK([data isEqualToData:fixture]);
            PanelResult *saved = [PanelResult new];
            request = start_panel(parent, directory, true, saved);
            if (!wait_for_panel(saved, request, interactive)) {
                outcome = EXIT_FAILURE;
            } else if (save_selected(saved, output, data)) {
                CHECK([[NSData dataWithContentsOfURL:output] isEqualToData:fixture]);
                puts(interactive ? "Dialog transfer: selected native Open path and atomically published native Save path passed."
                    : "Dialog transfer: fixture-selected Open and Save paths passed through the bridge and atomic writer.");
            } else {
                outcome = saved.status == FILEDIALOGBRIDGE_CANCELLED ? 2 : EXIT_FAILURE;
            }
        } else {
            outcome = opened.status == FILEDIALOGBRIDGE_CANCELLED ? 2 : EXIT_FAILURE;
        }
        if (outcome == 2) {
            CHECK([[NSFileManager.defaultManager contentsOfDirectoryAtPath:directory.path error:NULL]
                isEqualToArray:@[input.lastPathComponent]]);
            puts("Dialog transfer: cancelled in native panel; no output written.");
        }
        if (outcome != EXIT_SUCCESS) CHECK(![NSFileManager.defaultManager fileExistsAtPath:output.path]);
    } else {
        PanelResult *cancelled = [PanelResult new];
        filedialogbridge_request *request = start_panel(parent, directory, true, cancelled);
        CHECK(filedialogbridge_cancel(request) == FILEDIALOGBRIDGE_OK);
        CHECK(wait_for_panel(cancelled, request, false));
        CHECK(cancelled.status == FILEDIALOGBRIDGE_CANCELLED && !save_selected(cancelled, output, fixture));

        PanelResult *closed = [PanelResult new];
        request = start_panel(parent, directory, true, closed);
        CHECK(wh_window_request_close(window, NULL) == WH_OK);
        CHECK(wait_for_panel(closed, request, false));
        CHECK(closed.status == FILEDIALOGBRIDGE_CANCELLED && !save_selected(closed, output, fixture));
        CHECK(![NSFileManager.defaultManager fileExistsAtPath:output.path]);
        CHECK([[NSFileManager.defaultManager contentsOfDirectoryAtPath:directory.path error:NULL]
            isEqualToArray:@[input.lastPathComponent]]);
        puts("Dialog transfer: cancellation and parent close left the output folder unchanged.");
    }
    CHECK(wh_window_destroy(window) == WH_OK);
    CHECK(wh_context_destroy(host) == WH_OK);
    CHECK([NSFileManager.defaultManager removeItemAtURL:directory error:NULL]);
    return outcome;
}
