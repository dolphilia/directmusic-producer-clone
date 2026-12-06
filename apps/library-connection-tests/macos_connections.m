#import <AppKit/AppKit.h>

#include "check.h"

#include <filedialogbridge/macos.h>
#include <ime/ime_macos.h>
#include <windowhost/macos.h>
#include <string.h>

void check_clipboard(int expected_count, char **expected);
void check_clipboard_transfer(const char *scratch);
int check_dialog_transfer(const char *scratch, bool interactive, bool select_files);
void install_dialog_selection_fixture(void);

static wh_window *create_window(wh_context *host)
{
    wh_window *window = NULL;
    const wh_window_options options = {"Producer library connection test", 500, 320, NULL, NULL, NULL};
    CHECK(wh_window_create(host, &options, &window) == WH_OK);
    return window;
}

typedef struct {
    filedialogbridge_request *request;
    unsigned calls;
} DialogCompletion;

static void complete_dialog(filedialogbridge_request *request, const filedialogbridge_result *result,
                            void *userdata)
{
    DialogCompletion *completion = userdata;
    CHECK(NSThread.isMainThread && request == completion->request && completion->calls == 0);
    CHECK(result->status == FILEDIALOGBRIDGE_CANCELLED && result->error == FILEDIALOGBRIDGE_OK);
    CHECK(result->path_count == 0 && result->paths == NULL);
    ++completion->calls;
    CHECK(filedialogbridge_destroy(request) == FILEDIALOGBRIDGE_OK);
    completion->request = NULL;
}

static void drain_main_queue(void)
{
    __block BOOL drained = NO;
    dispatch_async(dispatch_get_main_queue(), ^{ drained = YES; });
    const NSTimeInterval deadline = NSProcessInfo.processInfo.systemUptime + 3;
    while (!drained && NSProcessInfo.processInfo.systemUptime < deadline)
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.01, false);
    CHECK(drained);
}

static void check_dialog_parent(wh_context *host)
{
    wh_window *window = create_window(host);
    NSWindow *parent = wh_macos_window(window);
    const char *extensions[] = {"sgp"};
    filedialogbridge_options options = {.kind = FILEDIALOGBRIDGE_OPEN,
        .title = "Open Segment", .extensions = extensions, .extension_count = 1};
    DialogCompletion open = {0}, save = {0}, discarded = {0};

    CHECK(filedialogbridge_macos_start(parent, &options, complete_dialog, &open, &open.request)
        == FILEDIALOGBRIDGE_INVALID_PARENT);
    CHECK(open.request == NULL && open.calls == 0);
    parent.alphaValue = 0;
    CHECK(wh_window_set_shown(window, true) == WH_OK && parent.visible);
    CHECK(filedialogbridge_macos_start(parent, &options, complete_dialog, &open, &open.request)
        == FILEDIALOGBRIDGE_OK);
    CHECK(open.request && open.calls == 0);
    CHECK(filedialogbridge_macos_start(parent, &options, complete_dialog, &save, &save.request)
        == FILEDIALOGBRIDGE_PARENT_BUSY);
    CHECK(save.request == NULL && save.calls == 0);
    CHECK(filedialogbridge_cancel(open.request) == FILEDIALOGBRIDGE_OK && open.calls == 0);
    drain_main_queue();
    CHECK(open.calls == 1 && open.request == NULL && parent.attachedSheet == nil);

    CHECK(filedialogbridge_macos_start(parent, &options, complete_dialog, &discarded, &discarded.request)
        == FILEDIALOGBRIDGE_OK);
    CHECK(filedialogbridge_destroy(discarded.request) == FILEDIALOGBRIDGE_OK);
    discarded.request = NULL;
    drain_main_queue();
    CHECK(discarded.calls == 0 && parent.attachedSheet == nil);

    options.kind = FILEDIALOGBRIDGE_SAVE;
    options.title = "Save Segment";
    options.default_filename = "テスト Segment.sgp";
    CHECK(filedialogbridge_macos_start(parent, &options, complete_dialog, &save, &save.request)
        == FILEDIALOGBRIDGE_OK);
    CHECK(save.request && save.calls == 0);
    CHECK(wh_window_request_close(window, NULL) == WH_OK && wh_macos_window(window) == nil);
    CHECK(save.calls == 0);
    drain_main_queue();
    CHECK(save.calls == 1 && save.request == NULL && parent.attachedSheet == nil);
    CHECK(wh_window_destroy(window) == WH_OK);
    puts("Dialog: hidden parent, busy request, cancellation, destruction and owner close passed.");
}

@interface ConnectionEditor : NSView
@property(nonatomic, strong) IMEBridgeInputClient *bridge;
@end

@implementation ConnectionEditor
- (BOOL)acceptsFirstResponder { return YES; }
- (NSTextInputContext *)inputContext { return self.bridge.textInputContext; }
@end

typedef struct {
    char text[64];
    size_t length;
    ime_selection selection;
    uint64_t revision;
    bool marked;
} EditBuffer;

static ime_result read_document(void *userdata, ime_document_info *info)
{
    EditBuffer *buffer = userdata;
    *info = (ime_document_info){buffer->revision, buffer->length, buffer->selection};
    return IME_OK;
}

static ime_result read_text(void *userdata, uint64_t revision, ime_range range, char *out)
{
    EditBuffer *buffer = userdata;
    if (revision != buffer->revision) return IME_STALE;
    if (range.start > range.end || range.end > buffer->length) return IME_INVALID_ARGUMENT;
    memcpy(out, buffer->text + range.start, (size_t)(range.end - range.start));
    return IME_OK;
}

static ime_result apply_edit(void *userdata, const ime_transaction *transaction, uint64_t *revision)
{
    EditBuffer *buffer = userdata;
    if (transaction->base_revision != buffer->revision) return IME_STALE;
    EditBuffer next = *buffer;
    bool edited = false;
    for (size_t i = 0; i < transaction->edit_count; ++i) {
        const ime_edit *edit = &transaction->edits[i];
        switch (edit->type) {
        case IME_EDIT_SET_PREEDIT:
            next.marked = true;
            break;
        case IME_EDIT_CLEAR_PREEDIT:
            next.marked = false;
            break;
        case IME_EDIT_SET_SELECTION:
            next.selection = edit->data.selection;
            edited = true;
            break;
        case IME_EDIT_REPLACE: {
            const ime_range range = edit->data.replace.range;
            const ime_string text = edit->data.replace.text;
            if (range.start > range.end || range.end > next.length) return IME_INVALID_ARGUMENT;
            const size_t suffix = next.length - (size_t)range.end;
            const size_t retained = (size_t)range.start + suffix;
            if (text.length >= sizeof(next.text) - retained) return IME_OVERFLOW;
            memmove(next.text + range.start + text.length, next.text + range.end, suffix);
            if (text.length) memcpy(next.text + range.start, text.text, text.length);
            next.length = retained + text.length;
            next.text[next.length] = '\0';
            edited = true;
            break;
        }
        default:
            return IME_INVALID_ARGUMENT;
        }
    }
    if (next.selection.anchor > next.length || next.selection.cursor > next.length) return IME_INVALID_ARGUMENT;
    if (edited) ++next.revision;
    *buffer = next;
    *revision = next.revision;
    return IME_OK;
}

static ime_result locate_text(void *userdata, ime_range requested, ime_range *covered, ime_rect *rect)
{
    (void)userdata;
    *covered = requested;
    *rect = (ime_rect){40, 50, 2, 18};
    return IME_OK;
}

static void check_ime_host(wh_context *host, bool activate)
{
    wh_window *window = create_window(host);
    NSWindow *native = wh_macos_window(window);
    NSView *root = wh_macos_content_view(window);
    ConnectionEditor *editor = [[ConnectionEditor alloc] initWithFrame:NSMakeRect(20, 20, 240, 40)];
    [root addSubview:editor];

    const ime_config config = {.struct_size = sizeof(config), .backend = IME_BACKEND_MACOS};
    EditBuffer buffer = {.text = "A😀B", .length = sizeof("A😀B") - 1, .selection = {1, 5}, .revision = 1};
    const ime_client client = {.struct_size = sizeof(client), .userdata = &buffer,
        .get_document_info = read_document, .get_text = read_text, .apply_transaction = apply_edit,
        .get_text_rect = locate_text, .input_purpose = IME_INPUT_TEXT};
    ime_runtime *runtime = NULL;
    ime_surface *surface = NULL;
    ime_context *context = NULL;
    IMEBridgeInputClient *bridge = nil;
    CHECK(ime_runtime_create(&config, &runtime) == IME_OK);
    CHECK(ime_macos_attach(runtime, root, &surface) == IME_OK);
    CHECK(ime_context_create(surface, &client, &context) == IME_OK);
    CHECK(ime_macos_bind(context, editor, &bridge) == IME_OK);
    editor.bridge = bridge;
    CHECK(editor.inputContext != nil && (ime_context_get_capabilities(context) & IME_CAP_PREEDIT));
    CHECK(ime_context_focus(context) == IME_OK);

    const NSRange missing = NSMakeRange(NSNotFound, 0);
    [bridge insertText:@"遅延" replacementRange:missing];
    CHECK(!bridge.hasMarkedText && buffer.revision == 1 && strcmp(buffer.text, "A😀B") == 0);

    if (activate) {
        [native center];
        CHECK(wh_window_set_shown(window, true) == WH_OK);
        [NSApp activate];
        CHECK(wh_window_request_focus(window) == WH_OK);
        NSDate *deadline = [NSDate dateWithTimeIntervalSinceNow:15];
        while (!native.isKeyWindow && deadline.timeIntervalSinceNow > 0) {
            NSEvent *event = [NSApp nextEventMatchingMask:NSEventMaskAny untilDate:deadline
                                                  inMode:NSDefaultRunLoopMode dequeue:YES];
            if (event) [NSApp sendEvent:event];
        }
        if (!native.isKeyWindow)
            fprintf(stderr, "IME window did not become key (application active=%d, window visible=%d, accepts key=%d)\n",
                    NSApp.isActive, native.isVisible, native.canBecomeKeyWindow);
        CHECK(native.isKeyWindow && [native makeFirstResponder:editor]);
        CHECK(NSEqualRanges(bridge.selectedRange, NSMakeRange(1, 2)));
        [bridge setMarkedText:@"にほん" selectedRange:NSMakeRange(3, 0) replacementRange:missing];
        CHECK(bridge.hasMarkedText && buffer.marked && strcmp(buffer.text, "A😀B") == 0);
        const NSRect before = [bridge firstRectForCharacterRange:NSMakeRange(2, 0) actualRange:NULL];
        CHECK(NSHeight(before) == 18);
        const NSPoint origin = native.frame.origin;
        [native setFrameOrigin:NSMakePoint(origin.x + 20, origin.y + 10)];
        CHECK(ime_context_notify_layout_changed(context) == IME_OK);
        const NSRect after = [bridge firstRectForCharacterRange:NSMakeRange(2, 0) actualRange:NULL];
        CHECK(NSHeight(after) == 18 && NSMinX(after) - NSMinX(before) == 20 && NSMinY(after) - NSMinY(before) == 10);

        CHECK(ime_context_reset(context) == IME_OK);
        CHECK(!bridge.hasMarkedText && !buffer.marked && buffer.revision == 1 && strcmp(buffer.text, "A😀B") == 0);
        CHECK(NSEqualRanges(bridge.selectedRange, NSMakeRange(1, 2)));

        [bridge setMarkedText:@"にほん" selectedRange:NSMakeRange(3, 0) replacementRange:missing];
        CHECK(bridge.hasMarkedText && buffer.marked && buffer.revision == 1);
        [bridge insertText:@"日本" replacementRange:missing];
        CHECK(!bridge.hasMarkedText && !buffer.marked && buffer.revision == 2 && strcmp(buffer.text, "A日本B") == 0);
    }

    CHECK(ime_context_blur(context) == IME_OK);
    CHECK(ime_context_destroy(context) == IME_OK && bridge.textInputContext == nil);
    CHECK(ime_surface_destroy(surface) == IME_OK);
    CHECK(ime_runtime_destroy(runtime) == IME_OK);
    CHECK(wh_window_destroy(window) == WH_OK);
    puts(activate ? "IME: Japanese preedit, screen geometry, cancellation and retry passed."
        : "IME: AppKit binding, inactive-window isolation and teardown passed.");
}

int main(int argc, char **argv)
{
    @autoreleasepool {
        CHECK(argc >= 2);
        [NSApplication sharedApplication];
        if (argc == 2 && strcmp(argv[1], "--clipboard-probe") == 0) {
            check_clipboard(0, NULL);
        } else if (argc == 3 && strcmp(argv[1], "--clipboard-transfer") == 0) {
            check_clipboard_transfer(argv[2]);
        } else if (argc >= 3 && strcmp(argv[1], "--clipboard-match") == 0) {
            check_clipboard(argc - 2, argv + 2);
        } else if (argc == 3 && strcmp(argv[1], "--dialog-transfer") == 0) {
            return check_dialog_transfer(argv[2], true, true);
        } else if (argc == 3 && strcmp(argv[1], "--dialog-transfer-selected") == 0) {
            install_dialog_selection_fixture();
            return check_dialog_transfer(argv[2], false, true);
        } else if (argc == 3 && strcmp(argv[1], "--dialog-transfer-cancel") == 0) {
            return check_dialog_transfer(argv[2], false, false);
        } else {
            CHECK(argc == 2);
            wh_context *host = NULL;
            CHECK(wh_context_create(&host) == WH_OK);
            if (strcmp(argv[1], "--dialog-parent") == 0) {
                check_dialog_parent(host);
            } else {
                const bool activate = strcmp(argv[1], "--ime-key-window") == 0;
                CHECK(activate || strcmp(argv[1], "--ime-host") == 0);
                if (activate) {
                    CHECK(NSApp.activationPolicy == NSApplicationActivationPolicyRegular
                        || [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular]);
                    [NSApp finishLaunching];
                }
                check_ime_host(host, activate);
            }
            CHECK(wh_context_destroy(host) == WH_OK);
        }
    }
    return EXIT_SUCCESS;
}
