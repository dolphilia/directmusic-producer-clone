#import <AppKit/AppKit.h>
#import <QuartzCore/CALayer.h>

#include "AppKitDocumentHost.h"
#include "AppKitDocumentViewport.h"

#include <utility>

@interface ProducerDocumentHostView : NSView
@end

@implementation ProducerDocumentHostView
- (BOOL)isFlipped { return YES; }
- (void)didAddSubview:(NSView*)subview {
    [super didAddSubview:subview];
    // Keep the editor in AppKit's display pass when its native parent changes.
    subview.layer.drawsAsynchronously = NO;
}
@end

@interface ProducerDirectEditorView : NSView {
@public
    desktop::AppKitDocumentHost::Scroll scroll;
}
@end

@implementation ProducerDirectEditorView
- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstResponder { return YES; }
- (void)mouseDown:(NSEvent*)event { [self.window makeFirstResponder:self]; }
- (void)keyDown:(NSEvent*)event { [self.window keyDown:event]; }
- (void)scrollWheel:(NSEvent*)event {
    const auto flags = event.modifierFlags;
    if (const auto handler = scroll; handler && !(flags & (NSEventModifierFlagOption | NSEventModifierFlagControl | NSEventModifierFlagCommand))) {
        const auto precise = event.hasPreciseScrollingDeltas;
        const auto scale = precise ? 0.5f / 256.0f : 10.0f / 256.0f;
        const auto x = static_cast<float>(precise ? event.scrollingDeltaX : event.deltaX) * scale;
        const auto y = static_cast<float>(precise ? event.scrollingDeltaY : event.deltaY) * scale;
        const auto position = [self convertPoint:event.locationInWindow fromView:nil];
        if (handler({static_cast<float>(position.x), static_cast<float>(position.y)}, x, y,
                    (flags & NSEventModifierFlagShift) != 0)) return;
    }
    [super scrollWheel:event];
}
@end

namespace desktop {

bool isAppKitDirectEditorView(void* view) {
    return [static_cast<NSView*>(view) isKindOfClass:ProducerDirectEditorView.class];
}

AppKitDocumentHost::AppKitDocumentHost(std::string title, std::uint32_t colour)
    : view_([ProducerDocumentHostView new]) {
    auto* view = static_cast<NSView*>(view_);
    const auto channel = [colour](unsigned shift) { return ((colour >> shift) & 0xff) / 255.0; };
    view.clipsToBounds = YES;
    view.wantsLayer = YES;
    view.layer.drawsAsynchronously = NO;
    view.layer.backgroundColor = [NSColor colorWithSRGBRed:channel(16) green:channel(8)
        blue:channel(0) alpha:channel(24)].CGColor;
    [view setAccessibilityRole:NSAccessibilityWindowRole];
    [view setAccessibilityElement:YES];
    setTitle(title);
}

AppKitDocumentHost::~AppKitDocumentHost() {
    detach();
    [static_cast<NSView*>(view_) release];
}

void AppKitDocumentHost::attach(void* workspace) {
    auto* view = static_cast<NSView*>(view_);
    auto* parent = static_cast<NSView*>(workspace);
    if (view.superview == parent) return;
    [view removeFromSuperview];
    [parent addSubview:view];
}

void AppKitDocumentHost::detach() {
    [static_cast<NSView*>(view_) removeFromSuperview];
}

void AppKitDocumentHost::place(sequence::Rect bounds, bool visible) {
    auto* view = static_cast<NSView*>(view_);
    view.frame = NSMakeRect(bounds.x, bounds.y, bounds.width, bounds.height);
    view.hidden = !visible;
}

void AppKitDocumentHost::raise() {
    auto* view = static_cast<NSView*>(view_);
    auto* parent = view.superview;
    if (parent && parent.subviews.lastObject != view)
        [parent addSubview:view positioned:NSWindowAbove relativeTo:nil];
}

void AppKitDocumentHost::setTitle(const std::string& title) {
    auto* caption = [NSString stringWithUTF8String:title.c_str()];
    [static_cast<NSView*>(view_) setAccessibilityLabel:caption ? caption : @""];
}

bool AppKitDocumentHost::containsResponder(void* responder) const {
    auto* candidate = static_cast<NSResponder*>(responder);
    if (![candidate isKindOfClass:NSView.class]) return false;
    return [static_cast<NSView*>(candidate) isDescendantOf:static_cast<NSView*>(view_)];
}

void* AppKitDocumentHost::placeDirectEditor(sequence::Rect bounds, Scroll scroll) {
    auto* content = static_cast<ProducerDirectEditorView*>(directEditor_);
    if (!content) {
        content = [[[ProducerDirectEditorView alloc] initWithFrame:NSZeroRect] autorelease];
        content.clipsToBounds = YES;
        [static_cast<NSView*>(view_) addSubview:content];
        directEditor_ = content;
    }
    content.frame = NSMakeRect(bounds.x, bounds.y, bounds.width, bounds.height);
    content->scroll = std::move(scroll);
    return content;
}

void AppKitDocumentHost::focusDirectEditor() {
    auto* content = static_cast<NSView*>(directEditor_);
    [content.window makeFirstResponder:content];
}

AppKitDocumentViewport::AppKitDocumentViewport()
    : clip_([ProducerDocumentHostView new]), content_([ProducerDirectEditorView new]) {
    auto* clip = static_cast<NSView*>(clip_);
    clip.clipsToBounds = YES;
    [clip addSubview:static_cast<NSView*>(content_)];
}

AppKitDocumentViewport::~AppKitDocumentViewport() {
    detach();
    [static_cast<NSView*>(content_) release];
    [static_cast<NSView*>(clip_) release];
}

void* AppKitDocumentViewport::place(void* parent, sequence::Rect viewport, sequence::Rect content) {
    if (!parent || viewport.empty()) {
        detach();
        return nullptr;
    }
    auto* clip = static_cast<NSView*>(clip_);
    auto* host = static_cast<NSView*>(parent);
    clip.frame = NSMakeRect(viewport.x, viewport.y, viewport.width, viewport.height);
    if (clip.superview != host) [host addSubview:clip];
    static_cast<NSView*>(content_).frame = NSMakeRect(content.x, content.y, content.width, content.height);
    return content_;
}

void AppKitDocumentViewport::detach() { [static_cast<NSView*>(clip_) removeFromSuperview]; }

}
