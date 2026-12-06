#import <AppKit/AppKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

#include "AppKitFilePanel.h"
#include <utility>

@interface ProducerFilePanelFilter : NSObject <NSOpenSavePanelDelegate> {
@public
    NSSet<NSString*>* allowedExtensions;
    NSString* invalidExtensionMessage;
}
- (BOOL)acceptsURL:(NSURL*)url;
@end

@implementation ProducerFilePanelFilter
- (BOOL)acceptsURL:(NSURL*)url {
    if (!url.isFileURL)
        return NO;
    NSString* suffix = url.pathExtension.lowercaseString;
    return allowedExtensions.count == 0 || (suffix.length != 0 && [allowedExtensions containsObject:suffix]);
}

- (BOOL)panel:(id)sender validateURL:(NSURL*)url error:(NSError**)error {
    if ([self acceptsURL:url])
        return YES;
    if (error)
        *error = [NSError errorWithDomain:NSCocoaErrorDomain code:NSFileWriteInvalidFileNameError
                                userInfo:@{NSLocalizedDescriptionKey:invalidExtensionMessage}];
    return NO;
}

- (void)dealloc {
    [allowedExtensions release];
    [invalidExtensionMessage release];
    [super dealloc];
}
@end

namespace desktop {
namespace {

NSInteger runFilePanel(NSSavePanel* panel) {
    // Use the normal first-responder menu actions while the file panel owns keyboard focus.
    auto* original = [NSApp.mainMenu retain];
    auto* menu = [[[NSMenu alloc] initWithTitle:@""] autorelease];
    if (auto* applicationItem = original.itemArray.firstObject)
        [menu addItem:[[applicationItem copy] autorelease]];
    auto* edit = [[[NSMenu alloc] initWithTitle:NSLocalizedString(@"Edit", nil)] autorelease];
    [edit addItemWithTitle:NSLocalizedString(@"Undo", nil) action:@selector(undo:) keyEquivalent:@"z"];
    auto* redo = [edit addItemWithTitle:NSLocalizedString(@"Redo", nil) action:@selector(redo:) keyEquivalent:@"z"];
    redo.keyEquivalentModifierMask = NSEventModifierFlagCommand | NSEventModifierFlagShift;
    [edit addItem:[NSMenuItem separatorItem]];
    [edit addItemWithTitle:NSLocalizedString(@"Cut", nil) action:@selector(cut:) keyEquivalent:@"x"];
    [edit addItemWithTitle:NSLocalizedString(@"Copy", nil) action:@selector(copy:) keyEquivalent:@"c"];
    [edit addItemWithTitle:NSLocalizedString(@"Paste", nil) action:@selector(paste:) keyEquivalent:@"v"];
    [edit addItemWithTitle:NSLocalizedString(@"Select All", nil) action:@selector(selectAll:) keyEquivalent:@"a"];
    auto* editItem = [menu addItemWithTitle:edit.title action:nil keyEquivalent:@""];
    [menu setSubmenu:edit forItem:editItem];
    NSApp.mainMenu = menu;
    const auto response = [panel runModal];
    NSApp.mainMenu = original;
    [original release];
    return response;
}

} // namespace

struct AppKitFilePanel::State {
    explicit State(Mode mode)
        : panel([(mode == Mode::open ? [NSOpenPanel openPanel] : [NSSavePanel savePanel]) retain]) {}

    NSSavePanel* panel;
    ProducerFilePanelFilter* filter = [[ProducerFilePanelFilter alloc] init];
    Completion completed;
    bool running = false;

    ~State() {
        panel.delegate = nil;
        [panel release];
        [filter release];
    }
};

AppKitFilePanel::AppKitFilePanel(Mode mode, const Options& options, Completion completed)
    : state_(std::make_shared<State>(mode)) {
    state_->completed = std::move(completed);
    const auto panel = state_->panel;
    panel.title = [NSString stringWithUTF8String:options.title.c_str()];
    if (mode == Mode::open) {
        auto* open = static_cast<NSOpenPanel*>(panel);
        open.message = panel.title;
        open.canChooseFiles = YES;
        open.canChooseDirectories = NO;
        open.allowsMultipleSelection = options.allowMultiple;
    } else {
        panel.canCreateDirectories = YES;
        panel.extensionHidden = NO;
        if (!options.accessoryLabel.empty()) {
            auto* label = [NSTextField labelWithString:
                [NSString stringWithUTF8String:options.accessoryLabel.c_str()]];
            [label sizeToFit];
            panel.accessoryView = label;
        }
    }
    // SoundFont browsing is available while the Performance Options form is modal.
    panel.worksWhenModal = YES;
    auto* types = [NSMutableArray<UTType*> array];
    auto* suffixes = [NSMutableSet<NSString*> set];
    for (const auto& extension : options.extensions) {
        NSString* suffix = [NSString stringWithUTF8String:extension.c_str()].lowercaseString;
        [suffixes addObject:suffix];
        if (auto* type = [UTType typeWithFilenameExtension:suffix])
            [types addObject:type];
    }
    panel.allowedContentTypes = types;
    if (!options.initialPath.empty()) {
        NSString* initial = [NSString stringWithUTF8String:options.initialPath.c_str()];
        BOOL isDirectory = NO;
        [[NSFileManager defaultManager] fileExistsAtPath:initial isDirectory:&isDirectory];
        NSString* directory = isDirectory ? initial : initial.stringByDeletingLastPathComponent;
        panel.directoryURL = [NSURL fileURLWithPath:directory isDirectory:YES];
        if (!isDirectory)
            panel.nameFieldStringValue = initial.lastPathComponent;
    }
    state_->filter->allowedExtensions = [suffixes copy];
    state_->filter->invalidExtensionMessage = [[NSString alloc] initWithUTF8String:options.invalidExtensionMessage.c_str()];
    panel.delegate = state_->filter;

    const std::weak_ptr<State> weak = state_;
    // Enter the modal loop from AppKit's run loop so it can service the main queue.
    [NSTimer scheduledTimerWithTimeInterval:0 repeats:NO block:^(NSTimer*) {
        const auto state = weak.lock();
        if (!state || !state->completed)
            return;

        auto* native = state->panel;
        state->running = true;
        const auto result = runFilePanel(native);
        state->running = false;

        std::vector<std::filesystem::path> selected;
        if (result == NSModalResponseOK) {
            NSArray<NSURL*>* urls = @[];
            if (mode == Mode::open)
                urls = static_cast<NSOpenPanel*>(native).URLs;
            else if (native.URL)
                urls = @[native.URL];
            for (NSURL* url in urls) {
                const auto* filename = url.fileSystemRepresentation;
                if (!filename || ![state->filter acceptsURL:url]) {
                    selected.clear();
                    break;
                }
                selected.emplace_back(filename);
            }
        }
        [native orderOut:nil];
        if (auto completion = std::move(state->completed))
            completion(std::move(selected));
    }];
}

AppKitFilePanel::~AppKitFilePanel() {
    state_->completed = {};
    if (state_->running)
        [state_->panel cancel:nil];
}

} // namespace desktop
