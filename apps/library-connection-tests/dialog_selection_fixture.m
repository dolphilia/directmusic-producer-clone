#import <AppKit/AppKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#import <objc/runtime.h>

#include "check.h"

// This subprocess supplies the AppKit response; the bridge still constructs its
// options, owns the request and copies the selected URL on the main queue.
@interface ConnectionPanelResponse : NSObject
@property(nonatomic, copy) NSString *title, *message, *nameFieldStringValue;
@property(nonatomic, strong) NSURL *directoryURL;
@property(nonatomic, copy) NSArray<UTType *> *allowedContentTypes;
@property(nonatomic) BOOL allowsOtherFileTypes, allowsMultipleSelection, canChooseFiles, canChooseDirectories;
@property(nonatomic, readonly) NSURL *URL;
@property(nonatomic, readonly) NSArray<NSURL *> *URLs;
@end

@implementation ConnectionPanelResponse
- (NSURL *)URL { return [self.directoryURL URLByAppendingPathComponent:self.nameFieldStringValue]; }
- (NSArray<NSURL *> *)URLs { return @[[self.directoryURL URLByAppendingPathComponent:@"日本語 Input.sgp"]]; }
- (void)beginSheetModalForWindow:(NSWindow *)parent completionHandler:(void (^)(NSModalResponse))completion {
    CHECK(parent.visible && self.directoryURL.isFileURL && self.allowedContentTypes.count == 1);
    dispatch_async(dispatch_get_main_queue(), ^{ completion(NSModalResponseOK); });
}
@end

static id sample_panel(id cls, SEL selector)
{
    (void)cls;
    (void)selector;
    return [ConnectionPanelResponse new];
}

void install_dialog_selection_fixture(void)
{
    Method open = class_getClassMethod(NSOpenPanel.class, @selector(openPanel));
    Method save = class_getClassMethod(NSSavePanel.class, @selector(savePanel));
    CHECK(open && save);
    method_setImplementation(open, (IMP)sample_panel);
    method_setImplementation(save, (IMP)sample_panel);
}
