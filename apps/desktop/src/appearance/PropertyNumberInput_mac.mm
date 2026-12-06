#import <AppKit/AppKit.h>

#include "PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

#include <utility>

@interface ProducerNumberFormatter : NSFormatter {
@public
    NSUInteger maximumLength;
}
- (instancetype)initWithCharacters:(NSString*)characters;
@end

@implementation ProducerNumberFormatter {
    NSCharacterSet* disallowedCharacters;
}
- (instancetype)initWithCharacters:(NSString*)characters {
    if ((self = [super init]) && characters.length != 0)
        disallowedCharacters = [[[NSCharacterSet characterSetWithCharactersInString:characters] invertedSet] retain];
    return self;
}
- (void)dealloc {
    [disallowedCharacters release];
    [super dealloc];
}
- (NSString*)stringForObjectValue:(id)value {
    return [value isKindOfClass:NSString.class] ? value : @"";
}
- (BOOL)getObjectValue:(id*)value forString:(NSString*)string errorDescription:(NSString**)error {
    (void)error;
    if (value)
        *value = string;
    return YES;
}
- (BOOL)isPartialStringValid:(NSString*)text newEditingString:(NSString**)replacement
            errorDescription:(NSString**)error {
    (void)replacement;
    (void)error;
    return text.length <= maximumLength && (!disallowedCharacters ||
        [text rangeOfCharacterFromSet:disallowedCharacters].location == NSNotFound);
}
@end

@interface ProducerPropertyNumberCell : NSTextFieldCell {
@public
    NSPoint textOffset;
    BOOL drawsDisabledText;
    BOOL drawsUnfocusedText;
}
@end

@implementation ProducerPropertyNumberCell
- (void)drawInteriorWithFrame:(NSRect)frame inView:(NSView*)view {
    if (!drawsUnfocusedText || (!self.enabled && !drawsDisabledText)) return;
    const auto y = view.isFlipped ? textOffset.y : -textOffset.y;
    [super drawInteriorWithFrame:NSOffsetRect(frame, textOffset.x, y) inView:view];
}
@end

@interface ProducerPropertyNumber : NSTextField <NSTextFieldDelegate> {
@public
    desktop::PropertyNumberInput::Actions actions;
    std::string committed;
    desktop::PropertyNumberInput::Selection selection;
@private
    NSTextView* styledEditor;
    NSDictionary* formerSelection;
}
- (void)submitWithDelta:(int)delta;
- (void)advanceFocusBackwards:(BOOL)backwards;
- (std::string)editingValue;
- (void)applySelectionAppearance;
- (void)restoreSelectionAppearance;
@end

@implementation ProducerPropertyNumber

+ (Class)cellClass { return ProducerPropertyNumberCell.class; }

- (NSRect)accessibilityFrame {
    if (!self.window)
        return [super accessibilityFrame];
    const auto visibleBounds = NSIntersectionRect(self.bounds, self.visibleRect);
    return [self.window convertRectToScreen:[self convertRect:visibleBounds toView:nil]];
}

- (std::string)editingValue {
    NSString* text = self.currentEditor != nil ? self.currentEditor.string : self.stringValue;
    const auto* bytes = text.UTF8String;
    return bytes ? bytes : "";
}

- (void)submitWithDelta:(int)delta {
    if (!actions.submit)
        return;
    auto value = [self editingValue];
    if (delta != 0 || value != committed)
        actions.submit(std::move(value), delta);
}

- (void)advanceFocusBackwards:(BOOL)backwards {
    if (actions.submitOnTab)
        [self submitWithDelta:0];
    actions.tab(backwards);
}

- (void)controlTextDidChange:(NSNotification*)notification {
    (void)notification;
    auto* editor = static_cast<NSTextView*>(self.currentEditor);
    if (actions.change && editor && !editor.hasMarkedText)
        actions.change([self editingValue]);
}

- (void)controlTextDidEndEditing:(NSNotification*)notification {
    (void)notification;
    [self restoreSelectionAppearance];
    if (actions.blur) actions.blur([self editingValue]);
    else [self submitWithDelta:0];
    if (actions.focusChanged)
        actions.focusChanged();
}

- (void)controlTextDidBeginEditing:(NSNotification*)notification {
    (void)notification;
    [self applySelectionAppearance];
    if (actions.focusChanged)
        actions.focusChanged();
}

- (void)applySelectionAppearance {
    using Selection = desktop::PropertyNumberInput::Selection;
    auto* input = static_cast<NSTextView*>(self.currentEditor);
    if (selection == Selection::system || input == nil || input == styledEditor)
        return;
    [self restoreSelectionAppearance];
    styledEditor = [input retain];
    formerSelection = [input.selectedTextAttributes copy];
    const bool blue = selection == Selection::blue;
    const auto tint = blue ? [NSColor colorWithSRGBRed:10.0/255.0 green:85.0/255.0 blue:173.0/255.0 alpha:1]
                           : [NSColor colorWithSRGBRed:188.0/255.0 green:184.0/255.0 blue:1 alpha:1];
    input.selectedTextAttributes = @{
        NSForegroundColorAttributeName: blue ? NSColor.whiteColor : NSColor.blackColor,
        NSBackgroundColorAttributeName: tint,
    };
}

- (void)restoreSelectionAppearance {
    if (styledEditor != nil)
        styledEditor.selectedTextAttributes = formerSelection;
    [styledEditor release];
    styledEditor = nil;
    [formerSelection release];
    formerSelection = nil;
}

- (BOOL)control:(NSControl*)control textView:(NSTextView*)editor doCommandBySelector:(SEL)command {
    (void)control;
    if (command == @selector(cancelOperation:)) {
        editor.string = [NSString stringWithUTF8String:committed.c_str()];
        if (actions.cancel)
            actions.cancel();
        return YES;
    }
    if (actions.spinsWithArrowKeys && (command == @selector(moveUp:) || command == @selector(moveDown:))) {
        [self submitWithDelta:command == @selector(moveUp:) ? 1 : -1];
        [editor selectAll:nil];
        return YES;
    }
    if (command == @selector(insertNewline:)) {
        auto returnPressed = actions.returnPressed;
        [self submitWithDelta:0];
        if (returnPressed) returnPressed();
        return YES;
    }
    if ((command == @selector(insertTab:) || command == @selector(insertBacktab:)) && actions.tab) {
        [self advanceFocusBackwards:command == @selector(insertBacktab:)];
        return YES;
    }
    return NO;
}

@end

namespace desktop {

PropertyNumberInput::PropertyNumberInput(std::string title, int maximumLength, Actions actions,
                                         std::string allowedCharacters, float fontSize,
                                         sequence::Point textOffset, Selection selection, bool drawsDisabledText)
    : field([ProducerPropertyNumber new]) {
    auto* editor = static_cast<ProducerPropertyNumber*>(field);
    editor->actions = std::move(actions);
    editor->selection = selection;
    auto* cell = static_cast<ProducerPropertyNumberCell*>(editor.cell);
    cell->textOffset = NSMakePoint(textOffset.x, textOffset.y);
    cell->drawsDisabledText = drawsDisabledText;
    cell->drawsUnfocusedText = YES;
    editor.delegate = editor;
    editor.editable = YES;
    editor.selectable = YES;
    editor.bordered = NO;
    editor.bezeled = NO;
    editor.drawsBackground = NO;
    editor.focusRingType = NSFocusRingTypeNone;
    editor.usesSingleLineMode = YES;
    editor.lineBreakMode = NSLineBreakByClipping;
    auto* font = [NSFont fontWithName:@"Lucida Grande" size:fontSize];
    editor.font = font ? font : [NSFont systemFontOfSize:fontSize];
    editor.textColor = NSColor.blackColor;
    auto* formatter = [[[ProducerNumberFormatter alloc]
        initWithCharacters:[NSString stringWithUTF8String:allowedCharacters.c_str()]] autorelease];
    formatter->maximumLength = static_cast<NSUInteger>(maximumLength);
    editor.formatter = formatter;
    setTitle(title);
    eventMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskLeftMouseDown | NSEventMaskKeyDown
        handler:^NSEvent*(NSEvent* event) {
            auto* window = editor.window;
            if (window == nil || !editor.enabled || (event.window ? event.window != window : !window.keyWindow))
                return event;
            if (event.type == NSEventTypeKeyDown) {
                auto* input = static_cast<NSTextView*>(editor.currentEditor);
                const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
                    | NSEventModifierFlagOption | NSEventModifierFlagShift);
                if (input == nil || window.firstResponder != input)
                    return event;
                // A floating peer can handle Tab before the field editor receives a text command.
                if (event.keyCode == 48 && editor->actions.handlesTabKey && editor->actions.tab && !input.hasMarkedText
                    && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
                    [editor advanceFocusBackwards:modifiers == NSEventModifierFlagShift];
                    return nil;
                }
                // A single-line AppKit field can consume vertical arrows before dispatching a text command.
                if (modifiers == 0 && editor->actions.spinsWithArrowKeys && editor->actions.submit && !input.hasMarkedText
                    && (event.keyCode == 125 || event.keyCode == 126)) {
                    [editor submitWithDelta:event.keyCode == 126 ? 1 : -1];
                    [editor.currentEditor selectAll:nil];
                    return nil;
                }
                const auto key = event.charactersIgnoringModifiers.lowercaseString;
                if (modifiers != NSEventModifierFlagCommand || key.length != 1)
                    return event;
                // The main menu still dispatches these shortcuts to the JUCE command manager.
                switch ([key characterAtIndex:0]) {
                    case 'a': [input selectAll:nil]; return nil;
                    case 'c': [input copy:nil]; return nil;
                    case 'x': [input cut:nil]; return nil;
                    case 'v': [input paste:nil]; return nil;
                    default: return event;
                }
            }
            const auto location = event.window ? event.locationInWindow
                                               : [window convertPointFromScreen:event.locationInWindow];
            const auto point = [editor convertPoint:location fromView:nil];
            if (!NSPointInRect(point, NSIntersectionRect(editor.bounds, editor.visibleRect)))
                return event;
            // The legacy peer still handles other clicks in the floating Properties window.
            if (editor->actions.handlesTabKey && !window.keyWindow)
                [window makeKeyWindow];
            if (editor.currentEditor != nil)
                [editor.currentEditor mouseDown:event];
            else {
                [editor selectText:nil];
                [editor applySelectionAppearance];
            }
            return editor.currentEditor == nil ? event : nil;
        }];
}

PropertyNumberInput::~PropertyNumberInput() {
    auto* editor = static_cast<ProducerPropertyNumber*>(field);
    if (eventMonitor)
        [NSEvent removeMonitor:static_cast<id>(eventMonitor)];
    [editor restoreSelectionAppearance];
    editor.delegate = nil;
    detach();
    [static_cast<NSView*>(clipView) release];
    [editor release];
}

void PropertyNumberInput::attach(void* parent, sequence::Rect frame, std::optional<sequence::Rect> clip, Host placement) {
    auto* editor = static_cast<ProducerPropertyNumber*>(field);
    auto* anchor = static_cast<NSView*>(parent);
    auto* host = placement == Host::parent ? anchor : static_cast<NSView*>(sequence::hostForNativeControls(anchor));
    if (host == nil) {
        detach();
        return;
    }
    const auto toHost = [anchor,host](sequence::Rect rect) {
        return [anchor convertRect:NSMakeRect(rect.x,rect.y,rect.width,rect.height) toView:host];
    };
    auto bounds = toHost(frame);
    if (clip) {
        const auto visible = NSIntersectionRect(bounds,toHost(*clip));
        if (NSIsEmptyRect(visible)) {
            detach();
            return;
        }
        if (!clipView) {
            auto* viewport = [NSView new];
            viewport.clipsToBounds = YES;
            clipView = viewport;
        }
        auto* viewport = static_cast<NSView*>(clipView);
        viewport.frame = visible;
        if (viewport.superview != host)
            [host addSubview:viewport positioned:NSWindowAbove relativeTo:nil];
        bounds = [host convertRect:bounds toView:viewport];
        host = viewport;
    } else [static_cast<NSView*>(clipView) removeFromSuperview];
    editor.frame = bounds;
    if (editor.superview != host) {
        [editor removeFromSuperview];
        [host addSubview:editor positioned:NSWindowAbove relativeTo:nil];
    }
}

void PropertyNumberInput::detach() {
    auto* editor = static_cast<ProducerPropertyNumber*>(field);
    [editor restoreSelectionAppearance];
    [editor removeFromSuperview];
    [static_cast<NSView*>(clipView) removeFromSuperview];
}

bool PropertyNumberInput::attached() const {
    return static_cast<ProducerPropertyNumber*>(field).superview != nil;
}

bool PropertyNumberInput::focused() const {
    auto* editor = static_cast<ProducerPropertyNumber*>(field);
    auto* input = editor.currentEditor;
    return input != nil && editor.window.firstResponder == input;
}

void PropertyNumberInput::setTitle(const std::string& title) {
    auto* editor = static_cast<ProducerPropertyNumber*>(field);
    [editor setAccessibilityTitle:[NSString stringWithUTF8String:title.c_str()]];
}

void PropertyNumberInput::setTooltip(const std::string& tooltip) {
    static_cast<ProducerPropertyNumber*>(field).toolTip = [NSString stringWithUTF8String:tooltip.c_str()];
}

void PropertyNumberInput::setCentered() {
    static_cast<ProducerPropertyNumber*>(field).alignment = NSTextAlignmentCenter;
}

void PropertyNumberInput::setDrawsUnfocusedText(bool draws) {
    auto* editor = static_cast<ProducerPropertyNumber*>(field);
    static_cast<ProducerPropertyNumberCell*>(editor.cell)->drawsUnfocusedText = draws;
    editor.needsDisplay = YES;
}

void PropertyNumberInput::setTextColour(std::uint32_t argb) {
    static_cast<ProducerPropertyNumber*>(field).textColor =
        [NSColor colorWithSRGBRed:((argb >> 16) & 255) / 255.0
                            green:((argb >> 8) & 255) / 255.0
                             blue:(argb & 255) / 255.0 alpha:(argb >> 24) / 255.0];
}

void PropertyNumberInput::update(const std::string& committed, bool enabled, bool preserveFocus) {
    auto* editor = static_cast<ProducerPropertyNumber*>(field);
    editor->committed = committed;
    editor.enabled = enabled;
    editor.textColor = enabled ? NSColor.blackColor : [NSColor colorWithSRGBRed:100.0/255.0
        green:100.0/255.0 blue:100.0/255.0 alpha:1];
    auto* text = editor.currentEditor;
    if (text && preserveFocus)
        return;
    auto* value = [NSString stringWithUTF8String:committed.c_str()];
    if (![editor.stringValue isEqualToString:value])
        editor.stringValue = value;
    if (text && ![text.string isEqualToString:value])
        text.string = value;
}

void PropertyNumberInput::commit() {
    [static_cast<ProducerPropertyNumber*>(field) submitWithDelta:0];
}

std::string PropertyNumberInput::text() const {
    return [static_cast<ProducerPropertyNumber*>(field) editingValue];
}

void PropertyNumberInput::focus() {
    auto* editor = static_cast<ProducerPropertyNumber*>(field);
    if (editor.enabled) {
        [editor selectText:nil];
        [editor applySelectionAppearance];
    }
}

void PropertyNumberInput::selectAll() {
    [static_cast<ProducerPropertyNumber*>(field).currentEditor selectAll:nil];
}

void PropertyNumberInput::spin(int delta) {
    auto* editor = static_cast<ProducerPropertyNumber*>(field);
    if (editor.enabled) {
        focus();
        [editor submitWithDelta:delta];
        selectAll();
    }
}

}
