#import <AppKit/AppKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

#include "AppKitFilePanel.h"
#include <filedialogbridge/macos.h>
#include <optional>
#include <sys/stat.h>
#include <utility>

@interface ProducerFilePanelFilter : NSObject <NSOpenSavePanelDelegate> {
@public
    NSSet<NSString*>* allowedExtensions;
    NSString* invalidExtensionMessage;
    NSString* existingSavePath;
    bool inspectSaveDestination;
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
    if ([self acceptsURL:url]) {
        if (inspectSaveDestination) {
            // Capture the destination while AppKit validates the save choice.
            [existingSavePath release];
            existingSavePath = nil;
            struct stat info {};
            if (const auto* path = url.fileSystemRepresentation; path && lstat(path, &info) == 0)
                existingSavePath = [url.path copy];
        }
        return YES;
    }
    if (error)
        *error = [NSError errorWithDomain:NSCocoaErrorDomain code:NSFileWriteInvalidFileNameError
                                userInfo:@{NSLocalizedDescriptionKey:invalidExtensionMessage}];
    return NO;
}

- (void)dealloc {
    [allowedExtensions release];
    [invalidExtensionMessage release];
    [existingSavePath release];
    [super dealloc];
}
@end

namespace desktop {
namespace {

NSMenu* filePanelMenu(NSMenu* original) {
    // Use the normal first-responder menu actions while the file panel owns keyboard focus.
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
    return menu;
}

class FilePanelMenu {
public:
    FilePanelMenu() { NSApp.mainMenu = menu_; }
    ~FilePanelMenu() {
        if (NSApp.mainMenu == menu_) NSApp.mainMenu = original_;
        [menu_ release];
        [original_ release];
    }

    FilePanelMenu(const FilePanelMenu&) = delete;
    FilePanelMenu& operator=(const FilePanelMenu&) = delete;

private:
    NSMenu* original_ = [NSApp.mainMenu retain];
    NSMenu* menu_ = [filePanelMenu(original_) retain];
};

NSInteger runFilePanel(NSSavePanel* panel) {
    const FilePanelMenu menu;
    return [panel runModal];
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
    state_->filter->inspectSaveDestination = mode == Mode::save;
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

        Selection selected;
        if (result == NSModalResponseOK) {
            NSArray<NSURL*>* urls = @[];
            if (mode == Mode::open)
                urls = static_cast<NSOpenPanel*>(native).URLs;
            else if (native.URL)
                urls = @[native.URL];
            for (NSURL* url in urls) {
                const auto* filename = url.fileSystemRepresentation;
                if (!filename || ![state->filter acceptsURL:url]) {
                    selected.paths.clear();
                    break;
                }
                selected.paths.emplace_back(filename);
            }
            if (mode == Mode::save && !selected.paths.empty())
                selected.replacesExistingFile = [state->filter->existingSavePath isEqualToString:native.URL.path];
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

struct AppKitOpenFileSheet::State {
    Completion completed;
    filedialogbridge_request* request = nullptr;
    filedialogbridge_error error = FILEDIALOGBRIDGE_OK;
    std::optional<FilePanelMenu> menu;

    ~State() { filedialogbridge_destroy(request); }

    static void finish(filedialogbridge_request*, const filedialogbridge_result* result, void* data) {
        auto& state = *static_cast<State*>(data);
        auto completed = std::move(state.completed);
        std::filesystem::path path;
        if (result->status == FILEDIALOGBRIDGE_SELECTED) path = result->paths[0];
        state.menu.reset();
        completed(result->status, result->error, std::move(path));
    }
};

AppKitOpenFileSheet::AppKitOpenFileSheet(void* parentView, const std::string& title,
                                       std::span<const char* const> extensions, Completion completed)
    : state_(std::make_unique<State>()) {
    state_->completed = std::move(completed);
    filedialogbridge_options options{};
    options.kind = FILEDIALOGBRIDGE_OPEN;
    options.title = title.c_str();
    options.extensions = extensions.data();
    options.extension_count = extensions.size();
    state_->error = filedialogbridge_macos_start([static_cast<NSView*>(parentView) window], &options,
                                                 State::finish, state_.get(), &state_->request);
    if (state_->error == FILEDIALOGBRIDGE_OK) state_->menu.emplace();
}

AppKitOpenFileSheet::~AppKitOpenFileSheet() = default;

filedialogbridge_error AppKitOpenFileSheet::startError() const { return state_->error; }

} // namespace desktop
