#include "macos_window.h"

#import <AppKit/AppKit.h>
#include <string.h>

#define GLFW_INCLUDE_NONE
#define GLFW_EXPOSE_NATIVE_COCOA
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

static bool native_to_bytes(NSString *text, NSRange native, PrototypeTextRange *bytes)
{
    if (native.location > text.length || native.length > text.length - native.location)
        return false;
    NSData *prefix = [[text substringToIndex:native.location] dataUsingEncoding:NSUTF8StringEncoding];
    NSData *slice = [[text substringWithRange:native] dataUsingEncoding:NSUTF8StringEncoding];
    if (!prefix || !slice)
        return false;
    *bytes = (PrototypeTextRange){prefix.length, slice.length};
    return true;
}

static NSRange bytes_to_native(const char *text, PrototypeTextRange bytes)
{
    const size_t size = strlen(text);
    if (bytes.start > size || bytes.length > size - bytes.start)
        return NSMakeRange(NSNotFound, 0);
    NSString *prefix = [[NSString alloc] initWithBytes:text length:bytes.start encoding:NSUTF8StringEncoding];
    NSString *slice = [[NSString alloc] initWithBytes:text + bytes.start length:bytes.length encoding:NSUTF8StringEncoding];
    return prefix && slice ? NSMakeRange(prefix.length, slice.length) : NSMakeRange(NSNotFound, 0);
}

@interface ProducerTextInputView : NSView <NSTextInputClient>
@property(nonatomic, assign) PrototypeTextCallbacks callbacks;
@property(nonatomic, strong) NSTextInputContext *producerInputContext;
@end

@implementation ProducerTextInputView
- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstResponder { return YES; }
- (NSView *)hitTest:(NSPoint)point { (void)point; return nil; }
- (NSTextInputContext *)inputContext { return self.producerInputContext; }
- (void)keyDown:(NSEvent *)event { [self interpretKeyEvents:@[event]]; }

- (BOOL)performKeyEquivalent:(NSEvent *)event {
    const PrototypeTextCallbacks callbacks = self.callbacks;
    const NSEventModifierFlags flags = event.modifierFlags;
    if (!callbacks.field || !(flags & NSEventModifierFlagCommand) ||
        (flags & (NSEventModifierFlagControl | NSEventModifierFlagOption)))
        return [super performKeyEquivalent:event];
    const bool shift = (flags & NSEventModifierFlagShift) != 0;
    NSString *key = event.charactersIgnoringModifiers.lowercaseString;
    if ([key isEqualToString:@"s"] || [key isEqualToString:@"w"]) {
        if (![self hasMarkedText]) {
            if ([key isEqualToString:@"w"])
                callbacks.command(callbacks.context, prototype_text_close);
            else
                callbacks.command(callbacks.context, shift ? prototype_text_save_project : prototype_text_save);
        }
        return YES;
    }
    if ([key isEqualToString:@"z"]) {
        if (prototype_field_history(callbacks.field, shift))
            callbacks.changed(callbacks.context);
        return YES;
    }
    if ([key isEqualToString:@"a"] || [key isEqualToString:@"x"] || [key isEqualToString:@"c"] || [key isEqualToString:@"v"]) {
        if ([self hasMarkedText])
            return YES;
        if ([key isEqualToString:@"a"]) {
            [self doCommandBySelector:@selector(selectAll:)];
            return YES;
        }
        NSPasteboard *pasteboard = NSPasteboard.generalPasteboard;
        if ([key isEqualToString:@"v"]) {
            NSString *text = [pasteboard stringForType:NSPasteboardTypeString];
            if (text)
                [self insertText:text replacementRange:NSMakeRange(NSNotFound, 0)];
            return YES;
        }
        const NSRange selection = [self selectedRange];
        if (selection.location != NSNotFound && selection.length) {
            [pasteboard clearContents];
            [pasteboard setString:[[self editorText] substringWithRange:selection] forType:NSPasteboardTypeString];
            if ([key isEqualToString:@"x"])
                [self insertText:@"" replacementRange:selection];
        }
        return YES;
    }
    return [super performKeyEquivalent:event];
}

- (NSString *)editorText {
    const PrototypeFieldEdit *field = self.callbacks.field;
    return field && field->text ? [NSString stringWithUTF8String:field->text] : @"";
}
- (NSRange)selectedRange {
    const PrototypeFieldEdit *field = self.callbacks.field;
    return field && field->text ? bytes_to_native(field->text, field->selection) : NSMakeRange(NSNotFound, 0);
}
- (NSRange)markedRange {
    const PrototypeFieldEdit *field = self.callbacks.field;
    return field && field->before_composition ? bytes_to_native(field->text, field->marked) : NSMakeRange(NSNotFound, 0);
}
- (BOOL)hasMarkedText { return [self markedRange].location != NSNotFound; }
- (NSArray<NSAttributedStringKey> *)validAttributesForMarkedText {
    return @[NSUnderlineStyleAttributeName, NSMarkedClauseSegmentAttributeName];
}
- (NSAttributedString *)attributedSubstringForProposedRange:(NSRange)range actualRange:(NSRangePointer)actual {
    NSString *text = [self editorText];
    PrototypeTextRange bytes;
    if (!native_to_bytes(text, range, &bytes))
        return nil;
    if (actual)
        *actual = range;
    return [[NSAttributedString alloc] initWithString:[text substringWithRange:range]];
}
- (void)insertText:(id)value replacementRange:(NSRange)replacement {
    const PrototypeTextCallbacks callbacks = self.callbacks;
    if (!callbacks.field)
        return;
    NSString *text = [value isKindOfClass:NSAttributedString.class] ? [value string] : value;
    const char *utf8 = text.UTF8String;
    if (!utf8 || (!callbacks.multiline && strpbrk(utf8, "\r\n")))
        return;
    PrototypeTextRange target;
    const bool explicit_range = replacement.location != NSNotFound;
    if (explicit_range && !native_to_bytes([self editorText], replacement, &target))
        return;
    if (prototype_field_insert(callbacks.field, utf8, explicit_range ? &target : NULL))
        callbacks.changed(callbacks.context);
}
- (void)setMarkedText:(id)value selectedRange:(NSRange)selected replacementRange:(NSRange)replacement {
    const PrototypeTextCallbacks callbacks = self.callbacks;
    if (!callbacks.field)
        return;
    NSString *text = [value isKindOfClass:NSAttributedString.class] ? [value string] : value;
    const char *utf8 = text.UTF8String;
    PrototypeTextRange selection, target;
    const bool explicit_range = replacement.location != NSNotFound;
    if (!utf8 || !native_to_bytes(text, selected, &selection) ||
        (explicit_range && !native_to_bytes([self editorText], replacement, &target)))
        return;
    if (prototype_field_mark(callbacks.field, utf8, explicit_range ? &target : NULL, selection))
        callbacks.changed(callbacks.context);
}
- (void)unmarkText {
    const PrototypeTextCallbacks callbacks = self.callbacks;
    if (callbacks.field) {
        prototype_field_unmark(callbacks.field);
        callbacks.changed(callbacks.context);
    }
}
- (NSRect)firstRectForCharacterRange:(NSRange)range actualRange:(NSRangePointer)actual {
    const PrototypeTextCallbacks callbacks = self.callbacks;
    PrototypeTextRange bytes;
    if (!callbacks.field || !native_to_bytes([self editorText], range, &bytes)) {
        range = [self selectedRange];
        if (!callbacks.field || !native_to_bytes([self editorText], range, &bytes))
            return NSZeroRect;
    }
    if (actual)
        *actual = NSMakeRange(range.location, 0);
    const PrototypeRect caret = callbacks.caret(callbacks.context, bytes.start);
    const NSRect visible = NSIntersectionRect(self.bounds, NSMakeRect(caret.x, caret.y, caret.width, caret.height));
    return NSIsEmptyRect(visible) ? NSZeroRect : [self.window convertRectToScreen:[self convertRect:visible toView:nil]];
}
- (NSUInteger)characterIndexForPoint:(NSPoint)screen_point {
    const PrototypeTextCallbacks callbacks = self.callbacks;
    if (!callbacks.field)
        return NSNotFound;
    const NSPoint local = [self convertPoint:[self.window convertPointFromScreen:screen_point] fromView:nil];
    if (callbacks.hit) {
        const size_t index = callbacks.hit(callbacks.context, (float)local.x, (float)local.y);
        return bytes_to_native(callbacks.field->text, (PrototypeTextRange){index, 0}).location;
    }
    NSString *text = [self editorText];
    NSUInteger index = 0;
    while (index < text.length) {
        const NSUInteger next = NSMaxRange([text rangeOfComposedCharacterSequenceAtIndex:index]);
        PrototypeTextRange left, right;
        if (!native_to_bytes(text, NSMakeRange(index, 0), &left) || !native_to_bytes(text, NSMakeRange(next, 0), &right))
            break;
        const float midpoint = (callbacks.caret(callbacks.context, left.start).x + callbacks.caret(callbacks.context, right.start).x) * 0.5f;
        if (local.x < midpoint)
            break;
        index = next;
    }
    return index;
}

- (void)doCommandBySelector:(SEL)selector {
    const PrototypeTextCallbacks callbacks = self.callbacks;
    if (!callbacks.field)
        return;
    NSString *text = [self editorText];
    NSRange selection = [self selectedRange];
    if (selector == @selector(insertNewline:)) {
        if ([self hasMarkedText])
            return;
        if (callbacks.multiline) {
            const char *newline = strpbrk(callbacks.field->text, "\r\n");
            NSString *ending = @"\n";
            if (newline && *newline == '\r')
                ending = newline[1] == '\n' ? @"\r\n" : @"\r";
            [self insertText:ending replacementRange:NSMakeRange(NSNotFound, 0)];
        } else {
            callbacks.finish(callbacks.context, true);
        }
        return;
    }
    if (selector == @selector(insertTab:) && callbacks.multiline) {
        if (![self hasMarkedText])
            [self insertText:@"\t" replacementRange:NSMakeRange(NSNotFound, 0)];
        return;
    }
    if (selector == @selector(cancelOperation:)) {
        if (prototype_field_cancel_composition(callbacks.field))
            callbacks.changed(callbacks.context);
        else
            callbacks.finish(callbacks.context, false);
        return;
    }
    if (selection.location == NSNotFound || [self hasMarkedText])
        return;
    if (callbacks.hit && (selector == @selector(moveUp:) || selector == @selector(moveDown:))) {
        const PrototypeRect caret = callbacks.caret(callbacks.context, callbacks.field->selection.start);
        const float step = selector == @selector(moveUp:) ? -0.5f : 1.5f;
        const size_t index = callbacks.hit(callbacks.context, caret.x, caret.y + step * caret.height);
        selection = bytes_to_native(callbacks.field->text, (PrototypeTextRange){index, 0});
    } else if (selector == @selector(selectAll:)) {
        selection = NSMakeRange(0, text.length);
    } else if (selector == @selector(moveLeft:)) {
        if (!selection.length && selection.location)
            selection.location = [text rangeOfComposedCharacterSequenceAtIndex:selection.location - 1].location;
        selection.length = 0;
    } else if (selector == @selector(moveRight:)) {
        if (selection.length)
            selection.location = NSMaxRange(selection);
        else if (selection.location < text.length)
            selection.location = NSMaxRange([text rangeOfComposedCharacterSequenceAtIndex:selection.location]);
        selection.length = 0;
    } else if (selector == @selector(deleteBackward:) || selector == @selector(deleteForward:)) {
        if (!selection.length && selector == @selector(deleteBackward:) && selection.location)
            selection = [text rangeOfComposedCharacterSequenceAtIndex:selection.location - 1];
        if (!selection.length && selector == @selector(deleteForward:) && selection.location < text.length)
            selection = [text rangeOfComposedCharacterSequenceAtIndex:selection.location];
        if (selection.length)
            [self insertText:@"" replacementRange:selection];
        return;
    } else {
        return;
    }
    PrototypeTextRange bytes;
    if (native_to_bytes(text, selection, &bytes) && prototype_field_select(callbacks.field, bytes))
        callbacks.changed(callbacks.context);
}
@end

void prototype_macos_update_text_input(PrototypeMacTextInput *input, PrototypeRect rect)
{
    ProducerTextInputView *view = (__bridge ProducerTextInputView *)input;
    NSView *host = view.superview;
    if (!host)
        return;
    const CGFloat y = host.isFlipped ? rect.y : NSHeight(host.bounds) - rect.y - rect.height;
    view.frame = NSMakeRect(rect.x, y, rect.width, rect.height);
    [view.inputContext invalidateCharacterCoordinates];
}

PrototypeMacTextInput *prototype_macos_begin_text_input(GLFWwindow *window, PrototypeRect rect,
                                                        PrototypeTextCallbacks callbacks)
{
    NSWindow *native = glfwGetCocoaWindow(window);
    ProducerTextInputView *view = [[ProducerTextInputView alloc] initWithFrame:NSZeroRect];
    view.callbacks = callbacks;
    view.producerInputContext = [[NSTextInputContext alloc] initWithClient:view];
    [native.contentView addSubview:view];
    prototype_macos_update_text_input((__bridge PrototypeMacTextInput *)view, rect);
    if (![native makeFirstResponder:view]) {
        [view removeFromSuperview];
        return NULL;
    }
    return (__bridge_retained PrototypeMacTextInput *)view;
}

void prototype_macos_end_text_input(PrototypeMacTextInput *input)
{
    if (!input)
        return;
    ProducerTextInputView *view = (__bridge_transfer ProducerTextInputView *)input;
    view.callbacks = (PrototypeTextCallbacks){0};
    [view.inputContext discardMarkedText];
    if (view.window.firstResponder == view)
        [view.window makeFirstResponder:view.superview];
    [view removeFromSuperview];
    view.producerInputContext = nil;
}
