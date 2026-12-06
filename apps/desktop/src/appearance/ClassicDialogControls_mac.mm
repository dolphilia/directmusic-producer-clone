#include "ClassicDialogControls_mac.h"
#include "NativeAppKitWindow.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

@implementation ProducerClassicPropertySlider
- (BOOL)isFlipped { return YES; }
- (void)drawRect:(NSRect)dirty { (void)dirty; }
- (NSString*)accessibilityTitle { return self.accessibilityLabel; }
- (id)accessibilityValue { return @(std::round(self.doubleValue * 100) / 100); }
- (NSRect)accessibilityFrame {
    return [self.window convertRectToScreen:[self convertRect:self.bounds toView:nil]];
}
- (BOOL)becomeFirstResponder { if (redraw) redraw(); return YES; }
- (BOOL)resignFirstResponder { if (redraw) redraw(); return YES; }
- (double)stepSize { return valueStep > 0 ? valueStep : 0.01; }
- (void)apply:(double)value commit:(BOOL)commit {
    if (!self.enabled || !std::isfinite(value)) return;
    const auto limited = std::clamp(value, self.minValue, self.maxValue);
    const auto next = valueStep > 0
        ? std::clamp(self.minValue + std::round((limited - self.minValue) / valueStep) * valueStep, self.minValue, self.maxValue)
        : std::round(limited * 100) / 100;
    self.doubleValue = next;
    if (change) change(next, commit);
    if (redraw) redraw();
}
- (void)trackPointer:(NSEvent*)event movement:(double)movement {
    const auto x = [self convertPoint:event.locationInWindow fromView:nil].x;
    const auto inset = horizontalTrackInset > 0 ? horizontalTrackInset : 4.0;
    const auto railWidth = std::max(1.0, self.bounds.size.width - 2 * inset);
    if (event.modifierFlags & (NSEventModifierFlagControl | NSEventModifierFlagOption | NSEventModifierFlagCommand)) {
        const auto scale = std::max(200.0, railWidth);
        const auto distance = std::clamp((std::abs(movement) - 1) / scale, 0.0, 0.5);
        dragPosition += std::copysign(0.2 * (1 - std::cos(std::numbers::pi * distance)), movement);
    } else dragPosition = (x - inset) / railWidth;
    dragPosition = std::clamp(dragPosition, 0.0, 1.0);
    [self apply:self.minValue + dragPosition * (self.maxValue - self.minValue) commit:NO];
}
- (void)mouseDown:(NSEvent*)event {
    if (!self.enabled) return;
    dragging = NO;
    [self.window makeFirstResponder:self];
    if ((event.modifierFlags & NSEventModifierFlagControl) && resetOnControlClick && resetOnControlClick()) return;
    const auto width = self.maxValue - self.minValue;
    dragPosition = width > 0 ? (self.doubleValue - self.minValue) / width : 0;
    dragging = YES;
    [self trackPointer:event movement:0];
}
- (void)mouseDragged:(NSEvent*)event { if (dragging) [self trackPointer:event movement:event.deltaX]; }
- (void)mouseUp:(NSEvent*)event {
    (void)event;
    if (!dragging) return;
    dragging = NO;
    [self apply:self.doubleValue commit:YES];
}
- (void)scrollWheel:(NSEvent*)event {
    if (NSEvent.pressedMouseButtons != 0 || !self.enabled) return;
    const auto x = event.hasPreciseScrollingDeltas ? event.scrollingDeltaX / 512.0 : event.deltaX * 10.0 / 256.0;
    const auto y = event.hasPreciseScrollingDeltas ? event.scrollingDeltaY / 512.0 : event.deltaY * 10.0 / 256.0;
    const auto range = (self.maxValue - self.minValue) * 0.15;
    const auto movement = (std::abs(x) > std::abs(y) ? -x : y) * (event.directionInvertedFromDevice ? -range : range);
    if (movement != 0) [self apply:self.doubleValue + std::copysign(std::max([self stepSize], std::abs(movement)), movement) commit:YES];
}
- (void)keyDown:(NSEvent*)event {
    if (!(event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl | NSEventModifierFlagOption | NSEventModifierFlagShift))) {
        switch (event.keyCode) {
            case 123: case 125: [self apply:self.doubleValue - [self stepSize] commit:YES]; return;
            case 124: case 126: [self apply:self.doubleValue + [self stepSize] commit:YES]; return;
            default: break;
        }
    }
    [super keyDown:event];
}
- (void)setAccessibilityValue:(id)value {
    if ([value isKindOfClass:NSNumber.class]) [self apply:[value doubleValue] commit:YES];
}
- (BOOL)accessibilityPerformIncrement { [self apply:self.doubleValue + [self stepSize] commit:YES]; return self.enabled; }
- (BOOL)accessibilityPerformDecrement { [self apply:self.doubleValue - [self stepSize] commit:YES]; return self.enabled; }
@end

@interface ProducerClassicDialogLabel : NSTextField
@end

@implementation ProducerClassicDialogLabel
- (void)drawRect:(NSRect)dirty { (void)dirty; }
- (NSView*)hitTest:(NSPoint)point { (void)point; return nil; }
@end

@implementation ProducerClassicDialogView
- (BOOL)isFlipped { return YES; }
- (NSView*)hitTest:(NSPoint)point {
    auto* hit = [super hitTest:point];
    return hit == self ? nil : hit;
}
@end

NSTextField* desktop::addClassicDialogLabel(NSView* parent, sequence::Rect bounds, const char* caption) {
    auto* label = [[ProducerClassicDialogLabel alloc] initWithFrame:NSMakeRect(bounds.x, bounds.y, bounds.width, bounds.height)];
    label.editable = NO;
    label.selectable = NO;
    label.stringValue = [NSString stringWithUTF8String:caption];
    [parent addSubview:label];
    [label release];
    return label;
}

float desktop::classicDialogCaptionHeight(std::string_view text, float latinHeight, float japaneseHeight) {
    auto* string = [[[NSString alloc] initWithBytes:text.data() length:text.size() encoding:NSUTF8StringEncoding] autorelease];
    for (NSUInteger index = 0; index < string.length; ++index) {
        const auto character = [string characterAtIndex:index];
        if ((character >= 0x3040 && character <= 0x30ff) || (character >= 0x3400 && character <= 0x9fff)
            || (character >= 0xf900 && character <= 0xfaff) || (character >= 0xff66 && character <= 0xff9f))
            return japaneseHeight;
    }
    return latinHeight;
}

NSView* desktop::hostForClassicDialog(NSView* peer) {
    auto* window = peer.window;
    if (!window) return nil;
    if (window.contentView == peer) {
        // Keep native accessibility elements beside the JUCE peer's own tree.
        auto* host = [[[NSView alloc] initWithFrame:peer.frame] autorelease];
        [peer retain];
        window.contentView = host;
        auto* container = static_cast<NSView*>(sequence::addPeerContainer(host));
        peer.frame = container.bounds;
        peer.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
        [container addSubview:peer];
        [peer release];
    }
    return static_cast<NSView*>(sequence::hostForNativeControls(peer));
}

bool desktop::snapshotClassicDialogView(NSView* view, const char* path) {
    @autoreleasepool {
        if (!view.window) return false;
        const auto region = view.bounds;
        [view displayIfNeeded];
        auto* bitmap = [view bitmapImageRepForCachingDisplayInRect:region];
        if (!bitmap) return false;
        sequence::drawIntoWindowSnapshot([&] { [view cacheDisplayInRect:region toBitmapImageRep:bitmap]; });
        auto* data = [bitmap representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
        auto* destination = [NSString stringWithUTF8String:path];
        return destination && [data writeToURL:[NSURL fileURLWithPath:destination] options:NSDataWritingAtomic error:nullptr];
    }
}

@implementation ProducerClassicDialogButton
- (void)drawRect:(NSRect)dirty { (void)dirty; }
- (BOOL)acceptsFirstResponder { return self.enabled; }
- (BOOL)performDocumentKeyEquivalent:(NSEvent*)event {
    const auto modifiers = event.modifierFlags
        & (NSEventModifierFlagShift | NSEventModifierFlagControl | NSEventModifierFlagOption | NSEventModifierFlagCommand);
    const auto activation = event.keyCode == 49 || event.keyCode == 36 || event.keyCode == 76;
    if (!cyclesDocumentKeyViews || !self.enabled || self.window.firstResponder != self
        || !activation || modifiers != 0) return NO;
    [self performClick:nil];
    return YES;
}
- (void)keyDown:(NSEvent*)event {
    if ([self performDocumentKeyEquivalent:event]) return;
    const auto modifiers = event.modifierFlags
        & (NSEventModifierFlagShift | NSEventModifierFlagControl | NSEventModifierFlagOption | NSEventModifierFlagCommand);
    if (cyclesDocumentKeyViews && event.keyCode == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
        desktop::NativeAppKitWindow::focusSiblingView(self, modifiers != 0);
        return;
    }
    [super keyDown:event];
}
- (BOOL)becomeFirstResponder {
    const auto accepted = [super becomeFirstResponder];
    if (accepted && redraw) redraw();
    return accepted;
}
- (BOOL)resignFirstResponder {
    const auto accepted = [super resignFirstResponder];
    if (accepted && redraw) redraw();
    return accepted;
}
- (void)setHovered:(BOOL)over pressed:(BOOL)down {
    if (hovered == over && pressed == down) return;
    hovered = over;
    pressed = down;
    if (redraw) redraw();
}
- (void)highlight:(BOOL)value {
    [super highlight:value];
    [self setHovered:hovered pressed:value];
}
- (void)updateTrackingAreas {
    [super updateTrackingAreas];
    if (tracking) [self removeTrackingArea:tracking];
    tracking = [[[NSTrackingArea alloc] initWithRect:NSZeroRect
        options:NSTrackingMouseEnteredAndExited | NSTrackingActiveInKeyWindow | NSTrackingInVisibleRect
        owner:self userInfo:nil] autorelease];
    [self addTrackingArea:tracking];
}
- (void)mouseEntered:(NSEvent*)event {
    (void)event;
    [self setHovered:YES pressed:trackingClick];
}
- (void)mouseExited:(NSEvent*)event {
    (void)event;
    [self setHovered:NO pressed:NO];
}
- (void)mouseDown:(NSEvent*)event {
    (void)event;
    if (!self.enabled) return;
    if (!preservesMouseFocus) [self.window makeFirstResponder:self];
    trackingClick = YES;
    [self setHovered:YES pressed:YES];
    if (const auto action = mousePress) action();
    if (activatesOnMouseDown) [self invoke:self];
}
- (void)mouseDragged:(NSEvent*)event {
    if (!trackingClick) return;
    const auto over = NSMouseInRect([self convertPoint:event.locationInWindow fromView:nil], self.bounds, self.flipped);
    [self setHovered:over pressed:over];
}
- (void)mouseUp:(NSEvent*)event {
    if (!trackingClick) return;
    trackingClick = NO;
    const auto over = NSMouseInRect([self convertPoint:event.locationInWindow fromView:nil], self.bounds, self.flipped);
    [self setHovered:over pressed:NO];
    if (over && !activatesOnMouseDown) [self invoke:self];
}
- (void)invoke:(id)sender {
    (void)sender;
    if (self.enabled && activate) activate();
}
- (void)resetPointerTracking {
    trackingClick = NO;
    [self setHovered:NO pressed:NO];
}
@end

@implementation ProducerClassicDialogCheckBox
- (NSString*)accessibilityRole { return NSAccessibilityCheckBoxRole; }
- (id)accessibilityValue { return @(self.state == NSControlStateValueOn); }
@end

@implementation ProducerRetainedClassicCheckBox
- (BOOL)accessibilityPerformPress {
    if (!self.enabled || self.hiddenOrHasHiddenAncestor || !self.window.isVisible) return NO;
    [self invoke:nil];
    return YES;
}
@end

@implementation ProducerClassicExactButton
- (NSRect)accessibilityFrame {
    return [self.window convertRectToScreen:[self convertRect:self.bounds toView:nil]];
}
@end

@implementation ProducerClassicToolbarButton
- (BOOL)isAccessibilityElement {
    return !NSIsEmptyRect(NSIntersectionRect(self.bounds, self.visibleRect)) && [super isAccessibilityElement];
}
- (NSString*)accessibilityRole { return NSAccessibilityButtonRole; }
- (NSRect)accessibilityFrame {
    const auto visible = NSIntersectionRect(self.bounds, self.visibleRect);
    return [self.window convertRectToScreen:[self convertRect:visible toView:nil]];
}
@end

@implementation ProducerClassicToolbarOptionButton
- (void)beginOptions {
    contextClick = YES;
    if (self.enabled && showOptions && !opensOptionsOnRelease) showOptions();
}
- (void)endOptions:(NSEvent*)event {
    contextClick = NO;
    const auto local = [self convertPoint:event.locationInWindow fromView:nil];
    if (self.enabled && showOptions && opensOptionsOnRelease && NSMouseInRect(local, self.bounds, self.flipped))
        showOptions();
}
- (void)mouseDown:(NSEvent*)event {
    if (showOptions && (event.modifierFlags & NSEventModifierFlagControl)) [self beginOptions];
    else [super mouseDown:event];
}
- (void)mouseUp:(NSEvent*)event {
    if (contextClick) [self endOptions:event];
    else [super mouseUp:event];
}
- (void)rightMouseDown:(NSEvent*)event {
    if (showOptions) [self beginOptions];
    else [super rightMouseDown:event];
}
- (void)rightMouseUp:(NSEvent*)event {
    if (contextClick) [self endOptions:event];
    else [super rightMouseUp:event];
}
- (void)resetPointerTracking {
    contextClick = NO;
    [super resetPointerTracking];
}
- (void)keyDown:(NSEvent*)event {
    const auto keys = NSEventModifierFlagCommand | NSEventModifierFlagControl |
                      NSEventModifierFlagOption | NSEventModifierFlagShift;
    if (self.enabled && showOptions && event.keyCode == 109 && (event.modifierFlags & keys) == NSEventModifierFlagShift)
        showOptions();
    else [super keyDown:event];
}
- (BOOL)accessibilityPerformShowMenu {
    if (!self.enabled || !showOptions) return NO;
    showOptions();
    return YES;
}
@end

@implementation ProducerClassicDialogRadio
- (NSString*)accessibilityRole { return NSAccessibilityRadioButtonRole; }
- (id)accessibilityValue { return @(self.state == NSControlStateValueOn); }
@end

@implementation ProducerClassicDialogReadout
- (NSString*)accessibilityRole { return NSAccessibilityTextFieldRole; }
- (id)accessibilityValue {
    const auto value = displayedValue ? displayedValue() : std::string{};
    return [NSString stringWithUTF8String:value.c_str()];
}
@end

@implementation ProducerClassicSpinButton
- (instancetype)init {
    if ((self = [super init])) {
        self.initialDelay = 0.4;
        self.repeatInterval = 0.1;
    }
    return self;
}
- (BOOL)acceptsFirstResponder { return NO; }
- (void)stopRepeating {
    [delayTimer invalidate];
    [repeatTimer invalidate];
    delayTimer = repeatTimer = nil;
}
- (void)mouseDown:(NSEvent*)event {
    [super mouseDown:event];
    if (!pressed || self.initialDelay <= 0) return;
    [self stopRepeating];
    delayTimer = [NSTimer scheduledTimerWithTimeInterval:self.initialDelay repeats:NO block:^(NSTimer*) {
        delayTimer = nil;
        if (pressed) [self invoke:self];
        repeatTimer = [NSTimer scheduledTimerWithTimeInterval:self.repeatInterval repeats:YES block:^(NSTimer*) {
            if (pressed) [self invoke:self];
        }];
    }];
}
- (void)mouseUp:(NSEvent*)event {
    [self stopRepeating];
    [super mouseUp:event];
}
@end

@implementation ProducerClassicDialogCombo
- (NSString*)accessibilityRole { return NSAccessibilityPopUpButtonRole; }
- (id)accessibilityValue {
    return selectedCaption ? [NSString stringWithUTF8String:selectedCaption().c_str()] : @"";
}
- (void)mouseDown:(NSEvent*)event {
    if (self.enabled && !(event.modifierFlags & NSEventModifierFlagControl) && openOnMouseDown) {
        [self.window makeFirstResponder:self];
        openOnMouseDown();
    }
}
@end

@implementation ProducerClassicDialogChoice
- (void)showContextMenuAt:(NSEvent*)event {
    desktop::sequence::Rect anchor{0, 0, static_cast<float>(self.bounds.size.width),
        static_cast<float>(self.bounds.size.height)};
    if (event) {
        const auto point = [self convertPoint:event.locationInWindow fromView:nil];
        anchor = {static_cast<float>(point.x), static_cast<float>(point.y), 1, 1};
    }
    if (const auto action = choiceContextMenu) action(desktop::NativeAppKitWindow::viewBoundsOnScreen(self, anchor));
}
- (void)mouseDown:(NSEvent*)event {
    contextClick = choiceContextMenu && (event.modifierFlags & NSEventModifierFlagControl);
    if (!contextClick) [super mouseDown:event];
}
- (void)mouseUp:(NSEvent*)event {
    if (std::exchange(contextClick, NO)) [self showContextMenuAt:event];
    else [super mouseUp:event];
}
- (void)rightMouseDown:(NSEvent*)event {
    if (!choiceContextMenu) [super rightMouseDown:event];
}
- (void)rightMouseUp:(NSEvent*)event {
    if (choiceContextMenu) [self showContextMenuAt:event];
    else [super rightMouseUp:event];
}
- (void)resetPointerTracking {
    contextClick = NO;
    [super resetPointerTracking];
}
- (void)keyDown:(NSEvent*)event {
    const auto modifiers = event.modifierFlags
        & (NSEventModifierFlagShift | NSEventModifierFlagControl | NSEventModifierFlagOption | NSEventModifierFlagCommand);
    if (self.enabled && choiceKey && (modifiers == 0 || modifiers == NSEventModifierFlagOption)
        && choiceKey(event.keyCode, modifiers == NSEventModifierFlagOption)) return;
    if (self.enabled && choiceContextMenu && event.keyCode == 109 && modifiers == NSEventModifierFlagShift) {
        [self showContextMenuAt:nil];
        return;
    }
    [super keyDown:event];
}
- (BOOL)isAccessibilityExpanded { return choiceExpanded; }
- (void)setChoiceExpanded:(BOOL)value { choiceExpanded = value; }
@end
