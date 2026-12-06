#import <AppKit/AppKit.h>

#include "ClassicTextInput.h"

#include <utility>

namespace {
NSUInteger scalarCount(NSString* text) {
    return [text lengthOfBytesUsingEncoding:NSUTF32LittleEndianStringEncoding] / sizeof(char32_t);
}

NSString* prefixByScalars(NSString* text, NSUInteger count) {
    NSUInteger end = 0;
    for (; count > 0 && end < text.length; --count) {
        const auto current = [text characterAtIndex:end++];
        if (CFStringIsSurrogateHighCharacter(current) && end < text.length
            && CFStringIsSurrogateLowCharacter([text characterAtIndex:end])) ++end;
    }
    return [text substringToIndex:end];
}
}

@interface ProducerLimitedTextEditor : NSTextView {
@public
    NSUInteger limit;
    BOOL digitsOnly;
    BOOL allowTextPaste;
@private
    BOOL pasting;
    BOOL composing;
}
@end

@implementation ProducerLimitedTextEditor
- (void)setMarkedText:(id)text selectedRange:(NSRange)selection replacementRange:(NSRange)range {
    const auto previous = std::exchange(composing, YES);
    [super setMarkedText:text selectedRange:selection replacementRange:range];
    composing = previous;
}

- (void)paste:(id)sender {
    const auto previous = std::exchange(pasting, YES);
    [super paste:sender];
    pasting = previous;
}

- (void)pasteAsPlainText:(id)sender {
    const auto previous = std::exchange(pasting, YES);
    [super pasteAsPlainText:sender];
    pasting = previous;
}

- (BOOL)shouldChangeTextInRange:(NSRange)range replacementString:(NSString*)replacement {
    if (!replacement || (!digitsOnly && composing) || NSMaxRange(range) > self.string.length)
        return [super shouldChangeTextInRange:range replacementString:replacement];
    static NSCharacterSet* nonDigits = [[NSCharacterSet characterSetWithCharactersInString:@"0123456789"].invertedSet retain];
    const auto retained = !digitsOnly || allowTextPaste
        ? scalarCount(self.string) - scalarCount([self.string substringWithRange:range])
        : self.string.length - range.length;
    const auto available = retained < limit ? limit - retained : 0;
    const bool keepText = !digitsOnly || (allowTextPaste && pasting);
    if ((keepText ? scalarCount(replacement) : replacement.length) <= available && (keepText
        || [replacement rangeOfCharacterFromSet:nonDigits].location == NSNotFound))
        return [super shouldChangeTextInRange:range replacementString:replacement];
    auto* text = keepText ? replacement
        : [[replacement componentsSeparatedByCharactersInSet:nonDigits] componentsJoinedByString:@""];
    if (allowTextPaste && !keepText && replacement.length != 0 && text.length == 0) return NO;
    text = keepText ? prefixByScalars(text, available) : [text substringToIndex:MIN(text.length, available)];
    if ([super shouldChangeTextInRange:range replacementString:text]) {
        [self.textStorage replaceCharactersInRange:range withString:text];
        self.selectedRange = NSMakeRange(range.location + text.length, 0);
        [self didChangeText];
    }
    return NO;
}
@end

@interface ProducerClassicTextCell : NSTextFieldCell {
@public
    NSPoint inset;
    BOOL showEndWhenClipped;
    BOOL centreUnfocusedText;
    NSUInteger digitLimit;
    NSUInteger characterLimit;
    BOOL allowTextPaste;
    ProducerLimitedTextEditor* limitedEditor;
}
@end

@implementation ProducerClassicTextCell
- (NSTextView*)fieldEditorForView:(NSView*)controlView {
    if (digitLimit == 0 && characterLimit == 0) return [super fieldEditorForView:controlView];
    if (!limitedEditor) {
        limitedEditor = [[ProducerLimitedTextEditor alloc] initWithFrame:NSZeroRect];
        limitedEditor.fieldEditor = YES;
        limitedEditor->digitsOnly = digitLimit != 0;
        limitedEditor->limit = digitLimit != 0 ? digitLimit : characterLimit;
        limitedEditor->allowTextPaste = allowTextPaste;
    }
    return limitedEditor;
}

- (void)dealloc {
    [limitedEditor release];
    [super dealloc];
}

- (NSRect)drawingRectForBounds:(NSRect)bounds {
    return [super drawingRectForBounds:NSInsetRect(bounds, inset.x, inset.y)];
}

- (void)drawInteriorWithFrame:(NSRect)frame inView:(NSView*)view {
    if ((showEndWhenClipped || centreUnfocusedText) && [static_cast<NSTextField*>(view) currentEditor] == nil) {
        const auto bounds = centreUnfocusedText ? NSInsetRect(frame, inset.x, 0) : [self drawingRectForBounds:frame];
        auto* text = self.attributedStringValue;
        const auto size = text.size;
        const bool revealEnd = showEndWhenClipped && size.width > bounds.size.width;
        if (revealEnd || centreUnfocusedText) {
            [NSGraphicsContext saveGraphicsState];
            if (self.drawsBackground) {
                [self.backgroundColor setFill];
                NSRectFill(frame);
            }
            NSRectClip(bounds);
            const auto left = revealEnd ? NSMaxX(bounds) - size.width : NSMinX(bounds);
            [text drawAtPoint:NSMakePoint(left, NSMidY(bounds) - size.height / 2)];
            [NSGraphicsContext restoreGraphicsState];
            return;
        }
    }
    [super drawInteriorWithFrame:frame inView:view];
}
@end

@interface ProducerClassicTextField : NSTextField <NSTextFieldDelegate> {
@public
    desktop::ClassicTextInput::Actions actions;
    std::function<void()> redrawFrame;
    NSSize editingInset;
    NSColor* selection;
    NSColor* selectionInk;
    BOOL reportsVisibleBounds;
@private
    NSTextView* styledEditor;
    NSDictionary* previousSelection;
    NSDictionary* previousMarkedText;
    NSColor* previousCaret;
    NSSize previousInset;
    BOOL previousBackground;
    BOOL previousUndo;
}
- (void)applyEditingAppearance:(NSTextView*)editor;
- (void)restoreEditingAppearance;
@end

@implementation ProducerClassicTextField

- (NSRect)accessibilityFrame {
    if (reportsVisibleBounds && self.window != nil)
        return [self.window convertRectToScreen:[self convertRect:NSIntersectionRect(self.bounds, self.visibleRect) toView:nil]];
    return [super accessibilityFrame];
}

- (void)controlTextDidBeginEditing:(NSNotification*)notification {
    (void)notification;
    auto* editor = static_cast<NSTextView*>(self.currentEditor);
    if (editor != nil) [self applyEditingAppearance:editor];
    if (actions.focusChanged) actions.focusChanged();
}

- (void)controlTextDidChange:(NSNotification*)notification {
    (void)notification;
    auto* editor = static_cast<NSTextView*>(self.currentEditor);
    if (editor != nil && !editor.hasMarkedText && actions.change) {
        const auto* value = editor.string.UTF8String;
        actions.change(value ? value : "");
    }
}

- (void)controlTextDidEndEditing:(NSNotification*)notification {
    (void)notification;
    [self restoreEditingAppearance];
    if (redrawFrame) redrawFrame();
    if (actions.focusChanged) actions.focusChanged();
    if (actions.blur) {
        const auto* value = self.stringValue.UTF8String;
        actions.blur(value ? value : "");
    } else if (actions.cancel) {
        actions.cancel(false);
    }
}

- (void)applyEditingAppearance:(NSTextView*)editor {
    if (editor == styledEditor) return;
    [self restoreEditingAppearance];
    styledEditor = [editor retain];
    previousSelection = [editor.selectedTextAttributes copy];
    previousMarkedText = [editor.markedTextAttributes copy];
    previousCaret = [editor.insertionPointColor retain];
    previousInset = editor.textContainerInset;
    if (editingInset.width != 0 || editingInset.height != 0) {
        editor.textContainerInset = NSMakeSize(previousInset.width + editingInset.width,
            previousInset.height + editingInset.height);
    }
    previousBackground = editor.drawsBackground;
    previousUndo = editor.allowsUndo;
    editor.drawsBackground = NO;
    editor.allowsUndo = YES;
    editor.insertionPointColor = self.textColor;
    editor.selectedTextAttributes = @{NSBackgroundColorAttributeName:selection, NSForegroundColorAttributeName:selectionInk};
    editor.markedTextAttributes = @{NSBackgroundColorAttributeName:selection, NSForegroundColorAttributeName:selectionInk,
        NSUnderlineStyleAttributeName:@(NSUnderlineStyleSingle), NSUnderlineColorAttributeName:self.textColor};
    if (redrawFrame) redrawFrame();
}

- (void)restoreEditingAppearance {
    if (styledEditor == nil) return;
    styledEditor.selectedTextAttributes = previousSelection;
    styledEditor.markedTextAttributes = previousMarkedText;
    styledEditor.insertionPointColor = previousCaret;
    if (editingInset.width != 0 || editingInset.height != 0) styledEditor.textContainerInset = previousInset;
    styledEditor.drawsBackground = previousBackground;
    styledEditor.allowsUndo = previousUndo;
    [previousSelection release];
    [previousMarkedText release];
    [previousCaret release];
    [styledEditor release];
    styledEditor = nil;
}

- (void)dealloc {
    [self restoreEditingAppearance];
    [selection release];
    [selectionInk release];
    [super dealloc];
}

- (BOOL)control:(NSControl*)control textView:(NSTextView*)editor doCommandBySelector:(SEL)command {
    (void)control;
    if (editor.hasMarkedText) return NO;
    if (command == @selector(cancelOperation:) && actions.cancel) {
        actions.cancel(true);
        return YES;
    }
    if ((command == @selector(insertNewline:) || command == @selector(insertNewlineIgnoringFieldEditor:)) && actions.submit) {
        const auto* value = editor.string.UTF8String;
        actions.submit(value ? value : "");
        return YES;
    }
    if ((command == @selector(insertTab:) || command == @selector(insertBacktab:)) && actions.tab) {
        actions.tab(command == @selector(insertBacktab:));
        return YES;
    }
    return NO;
}

@end

namespace desktop {
namespace {
NSColor* nativeColour(std::uint32_t colour) {
    const auto channel = [colour](int shift) { return ((colour >> shift) & 255) / 255.0; };
    return [NSColor colorWithSRGBRed:channel(16) green:channel(8) blue:channel(0) alpha:channel(24)];
}
}

ClassicTextInput::ClassicTextInput(std::string title, std::string value, Actions actions)
    : ClassicTextInput(std::move(title), std::move(value), std::move(actions), {}) {}

ClassicTextInput::ClassicTextInput(std::string title, std::string value, Actions actions, Style style)
    : field([ProducerClassicTextField new]), outlineColour(style.outlineColour),
      focusedOutlineColour(style.focusedOutlineColour), border(style.border) {
    auto* editor = static_cast<ProducerClassicTextField*>(field);
    if (style.textInset.x != 0 || style.textInset.y != 0 || style.showEndWhenClipped
        || style.centreUnfocusedText || style.digitLimit != 0 || style.characterLimit != 0) {
        auto* cell = [[[ProducerClassicTextCell alloc] initTextCell:@""] autorelease];
        cell->inset = NSMakePoint(style.textInset.x, style.textInset.y);
        cell->showEndWhenClipped = style.showEndWhenClipped;
        cell->centreUnfocusedText = style.centreUnfocusedText;
        cell->digitLimit = style.digitLimit;
        cell->characterLimit = style.characterLimit;
        cell->allowTextPaste = style.allowTextPaste;
        editor.cell = cell;
    }
    editor->actions = std::move(actions);
    editor->editingInset = NSMakeSize(style.editingInset.x, style.editingInset.y);
    if (border == Border::inset || focusedOutlineColour != 0) editor->redrawFrame = [this] {
        if (outline) outline->invalidate(outlineBounds);
    };
    editor.delegate = editor;
    editor.editable = style.editable;
    editor.selectable = YES;
    editor.bordered = border != Border::simpleInset && border != Border::none;
    editor.bezeled = NO;
    editor.drawsBackground = YES;
    editor.backgroundColor = nativeColour(style.background);
    editor.textColor = nativeColour(style.ink);
    editor->selection = [nativeColour(style.selection) retain];
    editor->selectionInk = [nativeColour(style.selectionInk) retain];
    editor.focusRingType = NSFocusRingTypeNone;
    editor.usesSingleLineMode = YES;
    editor.lineBreakMode = NSLineBreakByClipping;
    auto* font = [NSFont fontWithName:@"Lucida Grande" size:style.size];
    editor.font = font ? font : [NSFont systemFontOfSize:style.size];
    editor.stringValue = [NSString stringWithUTF8String:value.c_str()];
    editor.placeholderString = [NSString stringWithUTF8String:style.placeholder.c_str()];
    if (style.placeholderInk != 0) {
        editor.placeholderAttributedString = [[[NSAttributedString alloc] initWithString:editor.placeholderString
            attributes:@{NSForegroundColorAttributeName:nativeColour(style.placeholderInk)}] autorelease];
    }
    setTitle(title);
}

ClassicTextInput::~ClassicTextInput() {
    if (eventMonitor) [NSEvent removeMonitor:static_cast<id>(eventMonitor)];
    auto* editor = static_cast<ProducerClassicTextField*>(field);
    editor.delegate = nil;
    detach();
    [static_cast<NSView*>(clipView) release];
    [editor release];
}

bool ClassicTextInput::attachAndFocus(void* parent, sequence::Rect frame) {
    border = Border::focusOutline;
    return attach(parent, frame, std::nullopt, Host::peer) && focus();
}

bool ClassicTextInput::attach(void* parent, sequence::Rect frame, std::optional<sequence::Rect> clip, Host placement) {
    auto* anchor = static_cast<NSView*>(parent);
    auto* editor = static_cast<ProducerClassicTextField*>(field);
    editor->reportsVisibleBounds = placement == Host::peer;
    auto* host = placement == Host::peer ? anchor : static_cast<NSView*>(sequence::hostForNativeControls(anchor));
    if (host == nil) host = anchor;
    if (!host.window || frame.empty()) return false;
    const auto toHost = [anchor,host](sequence::Rect rect) {
        return [anchor convertRect:NSMakeRect(rect.x,rect.y,rect.width,rect.height) toView:host];
    };
    auto bounds = toHost(frame);
    if (clip) {
        if (!clipView) {
            auto* viewport = [NSView new];
            viewport.clipsToBounds = YES;
            clipView = viewport;
        }
        auto* viewport = static_cast<NSView*>(clipView);
        viewport.frame = NSIntersectionRect(bounds,toHost(*clip));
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
    if (border != Border::none && (outlineColour != 0 || border != Border::outline)) {
        outlineBounds = {0, 0, frame.width, frame.height};
        if (!outline) outline = std::make_unique<sequence::View>([this](auto& painter) {
            const auto width = outlineBounds.width, height = outlineBounds.height;
            if (border == Border::simpleInset) {
                const auto* editor = static_cast<ProducerClassicTextField*>(field);
                if (focusedOutlineColour != 0 && focused()) {
                    painter.fill({0, 0, width, 2}, focusedOutlineColour);
                    painter.fill({0, height - 2, width, 2}, focusedOutlineColour);
                    painter.fill({0, 2, 2, height - 4}, focusedOutlineColour);
                    painter.fill({width - 2, 2, 2, height - 4}, focusedOutlineColour);
                    return;
                }
                const auto edge = editor.enabled ? 0xff737373u : 0xffa5a5a5u;
                painter.fill({0, 0, width, 1}, edge);
                painter.fill({0, 0, 1, height - 1}, edge);
                painter.fill({0, height - 1, width, 1}, 0xffffffff);
                return;
            }
            if (border == Border::focusOutline) {
                painter.fill({0, 0, width, 1}, 0xff9c9cd5);
                painter.fill({0, 1, width, 1}, 0xffa4a4df);
                painter.fill({0, 2, 1, height - 2}, 0xffa4a4df);
                painter.fill({1, 2, 1, height - 2}, 0xffa9a9e7);
                painter.fill({width - 2, 2, 1, height - 2}, 0xffa9a9e7);
                painter.fill({width - 1, 2, 1, height - 2}, 0xffa4a4df);
                painter.fill({2, height - 2, width - 4, 1}, 0xffb4b4f5);
                painter.fill({2, height - 1, width - 4, 1}, 0xffacacea);
                return;
            }
            if (border == Border::inset) {
                const auto inset = focused() ? 1.0f : 0.0f;
                if (inset > 0) {
                    painter.fill({0, 0, width, 1}, 0xffa4a4df);
                    painter.fill({0, 0, 1, height}, 0xffa4a4df);
                    painter.fill({0, height - 1, width, 1}, 0xffacacea);
                    painter.fill({width - 1, 0, 1, height}, 0xffa4a4df);
                }
                painter.fill({inset, inset, width - 2 * inset, 1}, 0xff737373);
                painter.fill({inset, inset, 1, height - 2 * inset}, 0xff737373);
                painter.fill({inset + 1, inset + 1, width - 2 * inset - 2, 1}, 0xffc7c7c7);
                painter.fill({inset + 1, inset + 2, 1, height - 2 * inset - 3}, 0xffdadada);
                painter.fill({inset + 1, height - inset - 1, width - 2 * inset - 2, 1}, 0xffffffff);
                return;
            }
            if (border == Border::bevel) {
                const bool emphasize = focusedOutlineColour != 0 && focused();
                const auto edgeColour = emphasize ? focusedOutlineColour : outlineColour;
                const auto surround = emphasize ? 2.0f : edgeColour == 0 ? 0.0f : 1.0f;
                if (surround > 0) {
                    painter.fill({0, 0, width, surround}, edgeColour);
                    painter.fill({0, height - surround, width, surround}, edgeColour);
                    painter.fill({0, surround, surround, height - surround * 2}, edgeColour);
                    painter.fill({width - surround, surround, surround, height - surround * 2}, edgeColour);
                }
                painter.fill({surround, surround, width - 2 * surround, 1}, 0xffc7c7c7);
                painter.fill({surround + 1, surround + 1, width - 2 * surround - 2, 1}, 0xffdadada);
                painter.fill({surround + 2, surround + 2, width - 2 * surround - 4, 1}, 0xffececec);
                painter.fill({surround + 2, height - surround - 1, width - 2 * surround - 4, 1}, 0xffececec);
                for (const auto edge : {surround, width - surround - 3}) {
                    const bool left = edge == surround;
                    painter.fill({edge + (left ? 0 : 2), surround + 1, 1, height - 2 * surround - 1}, 0xffd5d5d5);
                    painter.fill({edge + 1, surround + 2, 1, height - 2 * surround - 2}, 0xffe3e3e3);
                    painter.fill({edge + (left ? 2 : 0), surround + 3, 1, height - 2 * surround - 4}, 0xfff1f1f1);
                }
                return;
            }
            painter.fill({0, 0, width, 2}, outlineColour);
            painter.fill({0, height - 2, width, 2}, outlineColour);
            painter.fill({0, 2, 2, height - 4}, outlineColour);
            painter.fill({width - 2, 2, 2, height - 4}, outlineColour);
        }, sequence::ViewOptions{.failureVariable = "PRODUCER_TEXT_INPUT_OUTLINE_SURFACE_FAILURE",
            .surfaceName = "Text input outline"});
        outline->attach(host, {static_cast<float>(bounds.origin.x), static_cast<float>(bounds.origin.y),
            static_cast<float>(bounds.size.width), static_cast<float>(bounds.size.height)});
    }
    if (eventMonitor) return true;
    eventMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskLeftMouseDown | NSEventMaskKeyDown
        handler:^NSEvent*(NSEvent* event) {
            auto* window = editor.window;
            auto* input = static_cast<NSTextView*>(editor.currentEditor);
            if (window == nil || input == nil || window.firstResponder != input) return event;
            if (event.type == NSEventTypeLeftMouseDown) {
                if (event.window != window || !NSPointInRect([editor convertPoint:event.locationInWindow fromView:nil], editor.visibleRect)) {
                    if (editor->actions.blur) [window makeFirstResponder:nil];
                    else if (editor->actions.cancel) editor->actions.cancel(false);
                }
                return event;
            }
            if (!window.keyWindow || (event.window != nil && event.window != window)) return event;
            const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
                | NSEventModifierFlagOption | NSEventModifierFlagShift);
            if (modifiers == 0 && editor->actions.step && !input.hasMarkedText
                && (event.keyCode == 125 || event.keyCode == 126)) {
                editor->actions.step(event.keyCode == 126 ? 1 : -1);
                [input selectAll:nil];
                return nil;
            }
            if (event.keyCode == 114 && modifiers == NSEventModifierFlagShift
                && [input isKindOfClass:[ProducerLimitedTextEditor class]]
                && static_cast<ProducerLimitedTextEditor*>(input)->allowTextPaste) {
                [input paste:nil];
                return nil;
            }
            const auto key = event.charactersIgnoringModifiers.lowercaseString;
            if (event.keyCode == 48 && editor->actions.tab && !input.hasMarkedText
                && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
                editor->actions.tab(modifiers == NSEventModifierFlagShift);
                return nil;
            }
            if ([key isEqualToString:@"z"]) {
                if (modifiers == NSEventModifierFlagCommand) { [input.undoManager undo]; return nil; }
                if (modifiers == (NSEventModifierFlagCommand | NSEventModifierFlagShift)) { [input.undoManager redo]; return nil; }
            }
            if (modifiers != NSEventModifierFlagCommand || key.length != 1) return event;
            switch ([key characterAtIndex:0]) {
                case 'a': [input selectAll:nil]; return nil;
                case 'c': [input copy:nil]; return nil;
                case 'x': [input cut:nil]; return nil;
                case 'v': [input paste:nil]; return nil;
                default: return event;
            }
        }];
    return true;
}

void ClassicTextInput::detach(bool commitOnBlur) {
    outline.reset();
    auto* editor = static_cast<ProducerClassicTextField*>(field);
    std::function<void(std::string)> blur;
    if (!commitOnBlur) blur = std::exchange(editor->actions.blur,{});
    [editor restoreEditingAppearance];
    resignFocus();
    [editor removeFromSuperview];
    [static_cast<NSView*>(clipView) removeFromSuperview];
    if (!commitOnBlur) editor->actions.blur = std::move(blur);
}

bool ClassicTextInput::attached() const {
    return static_cast<ProducerClassicTextField*>(field).superview != nil;
}

bool ClassicTextInput::focused() const {
    auto* editor = static_cast<ProducerClassicTextField*>(field);
    return editor.currentEditor != nil && editor.window.firstResponder == editor.currentEditor;
}

bool ClassicTextInput::focus() {
    auto* editor = static_cast<ProducerClassicTextField*>(field);
    if (!editor.window) return false;
    [editor selectText:nil];
    auto* activeEditor = static_cast<NSTextView*>(editor.currentEditor);
    if (!activeEditor) return false;
    [editor applyEditingAppearance:activeEditor];
    return true;
}

void ClassicTextInput::resignFocus() {
    if (focused()) [static_cast<ProducerClassicTextField*>(field).window makeFirstResponder:nil];
}

void ClassicTextInput::clearSelection() {
    auto* input = static_cast<NSTextView*>(static_cast<ProducerClassicTextField*>(field).currentEditor);
    if (input) input.selectedRange = NSMakeRange(NSMaxRange(input.selectedRange), 0);
}

std::string ClassicTextInput::text() const {
    auto* editor = static_cast<ProducerClassicTextField*>(field);
    auto* input = static_cast<NSTextView*>(editor.currentEditor);
    const auto* value = (input ? input.string : editor.stringValue).UTF8String;
    return value ? value : "";
}

void ClassicTextInput::setText(const std::string& value) {
    auto* editor = static_cast<ProducerClassicTextField*>(field);
    auto* text = [NSString stringWithUTF8String:value.c_str()];
    if (!text) return;
    if (![editor.stringValue isEqualToString:text]) editor.stringValue = text;
    auto* input = static_cast<NSTextView*>(editor.currentEditor);
    if (input && ![input.string isEqualToString:text]) {
        input.string = text;
        input.selectedRange = NSMakeRange(0, 0);
    }
}

void ClassicTextInput::setTitle(const std::string& title) {
    [static_cast<ProducerClassicTextField*>(field) setAccessibilityTitle:[NSString stringWithUTF8String:title.c_str()]];
}

void ClassicTextInput::setEnabled(bool enabled) {
    auto* editor = static_cast<ProducerClassicTextField*>(field);
    if (editor.enabled == enabled) return;
    editor.enabled = enabled;
    editor.backgroundColor = enabled || border == Border::simpleInset ? NSColor.whiteColor : nativeColour(0xffe9e9e9);
    if (outline && border == Border::simpleInset) outline->invalidate(outlineBounds);
}

void ClassicTextInput::setEditable(bool editable) {
    static_cast<ProducerClassicTextField*>(field).editable = editable;
}

void ClassicTextInput::setColours(std::uint32_t ink, std::uint32_t background) {
    auto* editor = static_cast<ProducerClassicTextField*>(field);
    editor.textColor = nativeColour(ink);
    editor.backgroundColor = nativeColour(background);
    if (auto* active = static_cast<NSTextView*>(editor.currentEditor)) {
        active.textColor = editor.textColor;
        active.insertionPointColor = editor.textColor;
    }
}

void ClassicTextInput::setTooltip(const std::string& value) {
    static_cast<ProducerClassicTextField*>(field).toolTip = [NSString stringWithUTF8String:value.c_str()];
}

}
