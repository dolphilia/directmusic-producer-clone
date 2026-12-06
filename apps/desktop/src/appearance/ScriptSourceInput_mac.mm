#import <AppKit/AppKit.h>

#include "ScriptSourceInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <utility>

@interface ProducerScriptSourceView : NSTextView <NSTextViewDelegate> {
@public
    desktop::ScriptSourceInput::Actions actions;
}
@end

@implementation ProducerScriptSourceView
- (BOOL)isAccessibilityEnabled { return YES; }

- (NSRect)accessibilityFrame {
    auto* viewport = self.enclosingScrollView;
    if (!viewport.window) return [super accessibilityFrame];
    return [viewport.window convertRectToScreen:[viewport convertRect:viewport.visibleRect toView:nil]];
}

- (void)textDidChange:(NSNotification*)notification {
    (void)notification;
    if (!self.hasMarkedText && actions.changed) actions.changed();
}

- (void)textDidEndEditing:(NSNotification*)notification {
    (void)notification;
    if (actions.blurred) actions.blurred();
}

- (void)sourceUndo:(id)sender {
    (void)sender;
    if (self.hasMarkedText) return;
    if (actions.changeHistory) actions.changeHistory(false);
    else [self.undoManager undo];
}

- (void)sourceRedo:(id)sender {
    (void)sender;
    if (self.hasMarkedText) return;
    if (actions.changeHistory) actions.changeHistory(true);
    else [self.undoManager redo];
}

- (NSMenu*)menuForEvent:(NSEvent*)event {
    auto* menu = [super menuForEvent:event];
    if (menu == nil || !self.editable) return menu;
    const auto hasHistoryAction = [&](SEL action) {
        for (NSMenuItem* item in menu.itemArray)
            if (item.action == action) return true;
        return false;
    };
    if (!hasHistoryAction(@selector(undo:)) && !hasHistoryAction(@selector(redo:))) {
        [menu insertItem:NSMenuItem.separatorItem atIndex:0];
        [menu insertItemWithTitle:@"Redo" action:@selector(redo:) keyEquivalent:@"" atIndex:0];
        [menu insertItemWithTitle:@"Undo" action:@selector(undo:) keyEquivalent:@"" atIndex:0];
    }
    for (NSMenuItem* item in menu.itemArray) {
        if (item.action == @selector(undo:) || item.action == @selector(redo:)) {
            item.action = item.action == @selector(redo:) ? @selector(sourceRedo:) : @selector(sourceUndo:);
            item.target = self;
        }
    }
    return menu;
}

- (BOOL)validateMenuItem:(NSMenuItem*)item {
    const auto action = item.action;
    if (action == @selector(sourceUndo:) || action == @selector(sourceRedo:)) {
        if (!self.editable || self.hasMarkedText) return NO;
        const auto redo = action == @selector(sourceRedo:);
        if (actions.canChangeHistory) return actions.canChangeHistory(redo);
        return redo ? self.undoManager.canRedo : self.undoManager.canUndo;
    }
    return [super validateMenuItem:item];
}
@end

namespace desktop {

ScriptSourceInput::ScriptSourceInput(Actions callbacks)
    : ScriptSourceInput(std::move(callbacks), {"Script Source"}) {}

ScriptSourceInput::ScriptSourceInput(Actions callbacks, Style style)
    : scroll([NSScrollView new]), editor([ProducerScriptSourceView new]) {
    auto* viewport = static_cast<NSScrollView*>(scroll);
    auto* input = static_cast<ProducerScriptSourceView*>(editor);
    input->actions = std::move(callbacks);
    input.delegate = input;
    input.richText = NO;
    input.importsGraphics = NO;
    input.automaticQuoteSubstitutionEnabled = NO;
    input.automaticDashSubstitutionEnabled = NO;
    input.automaticTextReplacementEnabled = NO;
    input.automaticSpellingCorrectionEnabled = NO;
    input.continuousSpellCheckingEnabled = NO;
    input.backgroundColor = NSColor.whiteColor;
    input.textColor = NSColor.blackColor;
    input.insertionPointColor = NSColor.blackColor;
    input.textContainerInset = NSMakeSize(1, 0);
    input.horizontallyResizable = !style.wrap;
    input.verticallyResizable = YES;
    input.maxSize = NSMakeSize(CGFLOAT_MAX, CGFLOAT_MAX);
    input.textContainer.containerSize = NSMakeSize(CGFLOAT_MAX, CGFLOAT_MAX);
    input.textContainer.widthTracksTextView = style.wrap;
    input.textContainer.heightTracksTextView = NO;
    input.autoresizingMask = style.wrap ? NSViewWidthSizable : NSViewNotSizable;
    input.allowsUndo = !input->actions.changeHistory;
    if (style.wrap) {
        auto* font = [NSFont fontWithName:@"Lucida Grande" size:10.5];
        input.font = font ? font : [NSFont systemFontOfSize:10.5];
        input.textContainerInset = NSMakeSize(0.5, 5.5);
    } else {
        auto* font = [NSFont fontWithName:@"Menlo" size:11];
        input.font = font ? font : [NSFont monospacedSystemFontOfSize:11 weight:NSFontWeightRegular];
    }
    [input setAccessibilityElement:YES];
    [input setAccessibilityTitle:[NSString stringWithUTF8String:style.title.c_str()]];
    if (!style.tooltip.empty()) input.toolTip = [NSString stringWithUTF8String:style.tooltip.c_str()];
    viewport.documentView = input;
    viewport.hasVerticalScroller = YES;
    viewport.hasHorizontalScroller = !style.wrap;
    viewport.autohidesScrollers = YES;
    viewport.scrollerStyle = NSScrollerStyleLegacy;
    viewport.backgroundColor = NSColor.whiteColor;
    const auto submitOnReturn = style.submitOnReturn;
    eventMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown handler:^NSEvent*(NSEvent* event) {
        auto* window = input.window;
        if (window == nil || window.firstResponder != input || !window.keyWindow
            || (event.window != nil && event.window != window)) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        const auto key = event.charactersIgnoringModifiers.lowercaseString;
        if (input.editable && !input.hasMarkedText) {
            if (input->actions.tab && ([key isEqualToString:@"\t"] || [key isEqualToString:@"\x19"])
                && (modifiers == 0 || modifiers == NSEventModifierFlagShift)
                && input->actions.tab(modifiers == NSEventModifierFlagShift)) return nil;
            if (input->actions.submit && ((modifiers & NSEventModifierFlagCommand) != 0 ||
                    (submitOnReturn && modifiers == 0))
                && ([key isEqualToString:@"\r"] || [key isEqualToString:@"\x03"])) {
                input->actions.submit();
                return nil;
            }
            if (input->actions.cancel && modifiers == 0 && [key isEqualToString:@"\x1b"]) {
                input->actions.cancel();
                return nil;
            }
        }
        if (key.length != 1) return event;
        const auto character = [key characterAtIndex:0];
        if (input.editable && character == 'z' && modifiers == (NSEventModifierFlagCommand | NSEventModifierFlagShift)) {
            [input sourceRedo:nil];
            return nil;
        }
        if (modifiers != NSEventModifierFlagCommand) return event;
        switch (character) {
            case 'a': [input selectAll:nil]; return nil;
            case 'c': [input copy:nil]; return nil;
            case 'x': if (input.editable) [input cut:nil]; return nil;
            case 'v': if (input.editable) [input pasteAsPlainText:nil]; return nil;
            case 'z': if (input.editable) [input sourceUndo:nil]; return nil;
            case 'y': if (input.editable) [input sourceRedo:nil]; return nil;
            default: return event;
        }
    }];
}

ScriptSourceInput::~ScriptSourceInput() {
    if (eventMonitor) [NSEvent removeMonitor:static_cast<id>(eventMonitor)];
    auto* input = static_cast<ProducerScriptSourceView*>(editor);
    input.delegate = nil;
    detach();
    [static_cast<NSView*>(clipView) release];
    [static_cast<NSScrollView*>(scroll) release];
    [input release];
}

bool ScriptSourceInput::attach(void* parent, sequence::Rect frame, std::optional<sequence::Rect> clip, Host placement) {
    auto* host = static_cast<NSView*>(parent);
    if (host.window == nil || frame.empty()) return false;
    auto* viewport = static_cast<NSScrollView*>(scroll);
    auto* input = static_cast<ProducerScriptSourceView*>(editor);
    auto bounds = NSMakeRect(frame.x, frame.y, frame.width, frame.height);
    if (clip) {
        auto* anchor = host;
        if (placement == Host::nextToPeer)
            if (auto* outer = static_cast<NSView*>(sequence::hostForNativeControls(anchor))) host = outer;
        bounds = [anchor convertRect:bounds toView:host];
        const auto visible = [anchor convertRect:NSMakeRect(clip->x,clip->y,clip->width,clip->height) toView:host];
        if (!clipView) {
            auto* view = [NSView new];
            view.clipsToBounds = YES;
            clipView = view;
        }
        auto* view = static_cast<NSView*>(clipView);
        view.frame = NSIntersectionRect(bounds,visible);
        if (view.superview != host) [host addSubview:view positioned:NSWindowAbove relativeTo:nil];
        bounds = [host convertRect:bounds toView:view];
        host = view;
    } else [static_cast<NSView*>(clipView) removeFromSuperview];
    viewport.frame = bounds;
    input.minSize = viewport.contentSize;
    if (viewport.superview != host) {
        [viewport removeFromSuperview];
        [input setFrameSize:viewport.contentSize];
        [host addSubview:viewport positioned:NSWindowAbove relativeTo:nil];
    }
    return true;
}

void ScriptSourceInput::detach() {
    [static_cast<NSScrollView*>(scroll) removeFromSuperview];
    [static_cast<NSView*>(clipView) removeFromSuperview];
}
bool ScriptSourceInput::attached() const { return static_cast<NSScrollView*>(scroll).superview != nil; }
bool ScriptSourceInput::focused() const {
    auto* input = static_cast<NSTextView*>(editor);
    return input.window.keyWindow && input.window.firstResponder == input;
}
void ScriptSourceInput::focus() {
    auto* input = static_cast<NSTextView*>(editor);
    [input.window makeFirstResponder:input];
}
bool ScriptSourceInput::hasMarkedText() const { return static_cast<NSTextView*>(editor).hasMarkedText; }
std::string ScriptSourceInput::text() const {
    const auto* utf8 = static_cast<NSTextView*>(editor).string.UTF8String;
    return utf8 ? utf8 : "";
}
void ScriptSourceInput::setText(const std::string& value) {
    auto* input = static_cast<NSTextView*>(editor);
    auto* text = [NSString stringWithUTF8String:value.c_str()];
    if (!text || [input.string isEqualToString:text]) return;
    const auto selection = input.selectedRange;
    input.string = text;
    const auto start = std::min(selection.location, text.length);
    input.selectedRange = NSMakeRange(start, std::min(selection.length, text.length - start));
}
void ScriptSourceInput::setEditable(bool editable) { static_cast<NSTextView*>(editor).editable = editable; }

}
