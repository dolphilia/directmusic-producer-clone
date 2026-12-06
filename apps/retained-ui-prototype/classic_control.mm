#include "classic_control.h"
#include "../desktop/src/appearance/ClassicButtonPaint.h"
#include "../desktop/src/appearance/PropertyFrame.h"

#include <uicomponents/classic.h>

#include <cstdio>
#include <vector>

using desktop::ClassicButtonState;
using desktop::sequence::Painter;
using desktop::sequence::Raster;
using ControlPaint = void (*)(Painter&, const UicWidgetInfo&, float);

@interface PrototypeClassicControl ()
- (void)notify:(UicEvent)event;
- (BOOL)radioInfoAtIndex:(NSInteger)index result:(UicWidgetInfo *)info;
- (BOOL)activateRadioAtIndex:(NSInteger)index;
@end

@interface PrototypeRadioOption : NSAccessibilityElement
@property(nonatomic, weak) PrototypeClassicControl *control;
@property(nonatomic) NSInteger index;
@end

@implementation PrototypeRadioOption
- (BOOL)isAccessibilityElement {
    UicWidgetInfo info;
    return self.control.isAccessibilityElement && [self.control radioInfoAtIndex:self.index result:&info];
}
- (NSString *)accessibilityRole { return NSAccessibilityRadioButtonRole; }
- (NSString *)accessibilityLabel {
    UicWidgetInfo info;
    return [self.control radioInfoAtIndex:self.index result:&info] && info.entry.label
        ? [NSString stringWithUTF8String:info.entry.label] : nil;
}
- (NSRect)accessibilityFrame {
    UicWidgetInfo info;
    if (!self.isAccessibilityElement || ![self.control radioInfoAtIndex:self.index result:&info]) return NSZeroRect;
    const auto& clip = info.entry.clip;
    return NSAccessibilityFrameInView(self.control, NSMakeRect(clip.x, clip.y, clip.width, clip.height));
}
- (BOOL)isAccessibilityEnabled {
    UicWidgetInfo info;
    return [self.control radioInfoAtIndex:self.index result:&info] && info.entry.enabled;
}
- (BOOL)isAccessibilityFocused {
    UicWidgetInfo info;
    return [self.control radioInfoAtIndex:self.index result:&info] && info.entry.focused
        && self.control.window.firstResponder == self.control;
}
- (id)accessibilityValue { return @(self.index == self.control.selectedRadioIndex ? 1 : 0); }
- (BOOL)accessibilityPerformPress {
    return self.isAccessibilityElement && [self.control activateRadioAtIndex:self.index];
}
@end

static void notifyControl(UicContext *ui, UicEvent event, void *data)
{
    (void)ui;
    [(__bridge PrototypeClassicControl *)data notify:event];
}

static desktop::sequence::Rect rasterRect(UicRect value)
{
    return {value.x, value.y, value.width, value.height};
}

static void drawClassicCommand(void* data, const UicDrawCommand* command)
{
    using desktop::sequence::Font;
    using desktop::sequence::TextAlignment;
    auto& painter = *static_cast<Painter*>(data);
    const auto bounds = rasterRect(command->bounds);
    painter.clip(rasterRect(command->clip), [&] {
        if (command->kind == UIC_FILL_RECT) {
            painter.fill(bounds, command->color);
        } else if (command->kind == UIC_FILL_ELLIPSE) {
            painter.ellipse(bounds, command->color);
        } else if (command->kind == UIC_TEXT && command->text) {
            const auto alignment = command->centered ? TextAlignment::centre : TextAlignment::left;
            painter.text(bounds, command->text, Font::caption, command->font_size, command->color, alignment);
        } else if (command->kind == UIC_STROKE_POLYLINE) {
            std::vector<desktop::sequence::Point> points;
            points.reserve(command->point_count);
            for (size_t i = 0; i < command->point_count; ++i)
                points.push_back({command->points[i].x, command->points[i].y});
            painter.stroke(points, command->line_width, command->color);
        }
    });
}

static void paintControl(Painter& painter, const UicWidgetInfo& info, float textHeight)
{
    const UicPainter target{.data = &painter, .draw = drawClassicCommand};
    if (info.role == UIC_CHECKBOX || info.role == UIC_RADIO) {
        const auto* label = info.entry.label;
        const float width = label && *label
            ? painter.textWidth(label, desktop::sequence::Font::caption, textHeight) : 0;
        if (info.role == UIC_RADIO)
            uic_classic_paint_radio(&info, textHeight, width, &target);
        else
            uic_classic_paint_checkbox(&info, textHeight, width, &target);
    } else {
        uic_classic_paint_button(&info, &target);
    }
}

static void paintReferenceControl(Painter& painter, const UicWidgetInfo& info, float textHeight)
{
    const auto& entry = info.entry;
    if (info.role == UIC_RADIO) {
        painter.clip(rasterRect(entry.clip), [&] {
            desktop::paintPropertyRadioButton(painter, rasterRect(entry.bounds), entry.label ? entry.label : "",
                textHeight, entry.enabled, info.checked, entry.pressed, entry.focused);
        });
        return;
    }
    if (info.role == UIC_CHECKBOX) {
        painter.clip(rasterRect(entry.clip), [&] {
            desktop::paintPropertyCheck(painter, rasterRect(entry.bounds), entry.label ? entry.label : "",
                textHeight, entry.enabled, info.checked, entry.pressed, entry.focused);
        });
        return;
    }
    const ClassicButtonState state{
        .label = entry.label ? entry.label : "",
        .enabled = entry.enabled,
        .hovered = entry.hovered,
        .pressed = entry.pressed,
        .focused = entry.focused,
    };
    painter.clip(rasterRect(entry.clip), [&] {
        desktop::paintClassicButton(painter, rasterRect(entry.bounds), state);
    });
}

static CGImageRef copyControlImage(Raster& raster, UicWidgetInfo info, double scale,
                                  ControlPaint paint = paintControl, float textHeight = 11) CF_RETURNS_RETAINED
{
    auto& entry = info.entry;
    entry.clip.x -= entry.bounds.x;
    entry.clip.y -= entry.bounds.y;
    entry.bounds.x = entry.bounds.y = 0;
    const auto bounds = rasterRect(entry.bounds);
    if (!raster.update(static_cast<int>(bounds.width), static_cast<int>(bounds.height), scale, bounds,
                       [&](auto& painter) { paint(painter, info, textHeight); }))
        return nullptr;
    return raster.copyImage(bounds);
}

static bool matchesReference(Raster& raster, const UicWidgetInfo& info, int scale,
                             CFDataRef actual, float textHeight = 11)
{
    const auto image = copyControlImage(raster, info, scale, paintReferenceControl, textHeight);
    if (!image) return false;
    const auto expected = CGDataProviderCopyData(CGImageGetDataProvider(image));
    CGImageRelease(image);
    if (!expected) return false;
    const bool match = CFEqual(actual, expected);
    CFRelease(expected);
    return match;
}

static bool checkButtonImage(Raster& raster, const UicWidgetInfo& info, const char* name,
                             int scale, uint32_t face, uint32_t upper, uint32_t lower, NSPoint* label)
{
    const auto image = copyControlImage(raster, info, scale);
    if (!image) return false;
    const auto width = static_cast<int>(CGImageGetWidth(image));
    const auto height = static_cast<int>(CGImageGetHeight(image));
    const auto stride = CGImageGetBytesPerRow(image);
    const auto data = CGDataProviderCopyData(CGImageGetDataProvider(image));
    CGImageRelease(image);
    if (!data) return false;

    const auto* bytes = CFDataGetBytePtr(data);
    const auto rgb = [bytes, stride](int x, int y) -> uint32_t {
        const auto* pixel = bytes + y * stride + x * 4;
        return (uint32_t{pixel[3]} << 24) | (uint32_t{pixel[0]} << 16)
            | (uint32_t{pixel[1]} << 8) | pixel[2];
    };
    bool passed = width == info.entry.bounds.width * scale && height == info.entry.bounds.height * scale
        && rgb(0, 0) == 0xffa0a0a0
        && rgb(10 * scale, scale) == upper
        && rgb(scale, 8 * scale) == upper
        && rgb(width - 2 * scale, 8 * scale) == lower
        && rgb(10 * scale, height - 2 * scale) == lower
        && rgb(10 * scale, 7 * scale) == face
        && rgb(4 * scale, 3 * scale) == (info.entry.focused ? 0xff000000 : face)
        && rgb(5 * scale, 3 * scale) == face;
    if (label && passed) {
        int left = width, top = height;
        for (int y = 5 * scale; y < height - 5 * scale; ++y)
            for (int x = 8 * scale; x < width - 8 * scale; ++x)
                if ((rgb(x, y) & 0xff) < 0x80) {
                    if (x < left) left = x;
                    if (y < top) top = y;
                }
        *label = NSMakePoint(left, top);
        passed = left != width && top != height;
    }
    if (passed) passed = matchesReference(raster, info, scale, data);
    CFRelease(data);
    if (!passed) std::fprintf(stderr, "Classic button reference mismatch: %s at %dx.\n", name, scale);
    return passed;
}

static bool checkClippedButton(Raster& raster, UicWidgetInfo info, int scale)
{
    info.entry.bounds.x = 18;
    info.entry.bounds.y = 32;
    info.entry.clip = {35, 35, 61, 17};
    const auto image = copyControlImage(raster, info, scale);
    if (!image) return false;
    const auto stride = CGImageGetBytesPerRow(image);
    const auto data = CGDataProviderCopyData(CGImageGetDataProvider(image));
    CGImageRelease(image);
    if (!data) return false;
    const auto* bytes = CFDataGetBytePtr(data);
    const bool passed = bytes[3] == 0 && bytes[5 * scale * stride + 26 * scale * 4 + 3] == 255
        && matchesReference(raster, info, scale, data);
    CFRelease(data);
    if (!passed) std::fprintf(stderr, "Clipped classic button reference mismatch at %dx.\n", scale);
    return passed;
}

static bool checkChoiceImages(UicWidgetInfo info)
{
    struct Case {
        const char* name;
        const char* label;
        float textHeight;
        float width;
        bool checked, enabled, pressed, focused, clipped;
    };
    const bool radio = info.role == UIC_RADIO;
    const char* caption = radio ? "Record Only" : "Enable Workspace Toolbar";
    const char* japanese = radio ? "録音時のみ" : "ワークスペースツールバーを有効にする";
    const Case cases[] = {
        {"unchecked", caption, 11, 230, false, true, false, false, false},
        {"checked", caption, 11, 230, true, true, false, false, false},
        {"pressed", caption, 11, 230, true, true, true, true, false},
        {"disabled unchecked", caption, 11, 230, false, false, false, false, false},
        {"disabled checked", caption, 11, 230, true, false, false, false, false},
        {"focused", caption, 11, 230, true, true, false, true, false},
        {"focused Japanese", japanese, 9, 230, true, true, false, true, false},
        {"focused without label", "", 11, 36, true, true, false, true, false},
        {"focused narrow", caption, 11, 23, true, true, false, true, false},
        {"offset and clipped", caption, 11, 230, true, true, false, true, true},
    };
    Raster raster;
    for (const auto& sample : cases) {
        info.checked = sample.checked;
        auto& entry = info.entry;
        entry.label = sample.label;
        entry.enabled = sample.enabled;
        entry.pressed = sample.pressed;
        entry.focused = sample.focused;
        entry.bounds = {12, 30, sample.width, radio ? 16.0f : 24.0f};
        entry.clip = sample.clipped ? UicRect{21, 34, 75, 15} : entry.bounds;
        for (int scale : {1, 2}) {
            const auto image = copyControlImage(raster, info, scale, paintControl, sample.textHeight);
            if (!image) return false;
            const auto data = CGDataProviderCopyData(CGImageGetDataProvider(image));
            CGImageRelease(image);
            if (!data) return false;
            const auto* bytes = CFDataGetBytePtr(data);
            const auto stride = static_cast<size_t>(sample.width) * scale * 4;
            const bool coverage = sample.clipped ? bytes[3] == 0 && bytes[8 * scale * stride + 10 * scale * 4 + 3] == 255
                : bytes[8 * scale * stride + 5 * scale * 4 + 3] == 255;
            const bool passed = coverage && matchesReference(raster, info, scale, data, sample.textHeight);
            CFRelease(data);
            if (!passed) {
                std::fprintf(stderr, "Classic %s reference mismatch: %s at %dx.\n",
                    radio ? "radio" : "checkbox", sample.name, scale);
                return false;
            }
        }
    }
    return true;
}

@implementation PrototypeClassicControl {
    UicContext *_ui;
    UicId _control;
    UicRole _role;
    Raster _raster;
    void (^_activate)(void);
    void (^_changed)(BOOL);
    UicId _radioOptions[2];
    NSArray<PrototypeRadioOption *> *_radioChildren;
    void (^_radioChanged)(NSInteger);
    void (^_cancel)(void);
}

- (instancetype)initWithFrame:(NSRect)frame {
    self = [super initWithFrame:frame];
    if (!self) return nil;
    const auto width = static_cast<float>(NSWidth(frame));
    const auto height = static_cast<float>(NSHeight(frame));
    _ui = uic_create(width, height);
    if (!_ui) return nil;
    [self addTrackingArea:[[NSTrackingArea alloc] initWithRect:NSZeroRect
        options:NSTrackingActiveInActiveApp | NSTrackingInVisibleRect | NSTrackingMouseEnteredAndExited
            | NSTrackingMouseMoved owner:self userInfo:nil]];
    return self;
}

- (instancetype)initButtonWithFrame:(NSRect)frame activate:(void (^)(void))activate {
    self = [self initWithFrame:frame];
    if (!self) return nil;
    _activate = [activate copy];
    _role = UIC_BUTTON;
    _control = uic_button(_ui, (UicWidgetSpec){
        .bounds = {0, 0, static_cast<float>(NSWidth(frame)), static_cast<float>(NSHeight(frame))}, .label = "Dock Tree"
    }, notifyControl, (__bridge void *)self);
    return _control ? self : nil;
}

- (instancetype)initCheckboxWithFrame:(NSRect)frame checked:(BOOL)checked changed:(void (^)(BOOL))changed {
    self = [self initWithFrame:frame];
    if (!self) return nil;
    _changed = [changed copy];
    _role = UIC_CHECKBOX;
    _control = uic_checkbox(_ui, (UicWidgetSpec){
        .bounds = {0, 0, static_cast<float>(NSWidth(frame)), static_cast<float>(NSHeight(frame))},
        .label = "Enable Workspace Toolbar"
    }, checked, notifyControl, (__bridge void *)self);
    return _control ? self : nil;
}

- (instancetype)initMetronomeWithFrame:(NSRect)frame selected:(NSInteger)selected
                                 changed:(void (^)(NSInteger))changed cancel:(void (^)(void))cancel {
    self = [self initWithFrame:frame];
    if (!self) return nil;
    _role = UIC_RADIO_GROUP;
    _radioChanged = [changed copy];
    _cancel = [cancel copy];
    const float width = static_cast<float>(NSWidth(frame));
    _control = uic_radio_group(_ui, (UicWidgetSpec){
        .bounds = {0, 0, width, static_cast<float>(NSHeight(frame))}, .label = "Metronome timing"
    }, notifyControl, (__bridge void *)self);
    if (!_control) return nil;
    const char *labels[] = {"Record Only", "All Playback"};
    NSMutableArray<PrototypeRadioOption *> *children = [NSMutableArray arrayWithCapacity:2];
    for (NSInteger i = 0; i < 2; ++i) {
        _radioOptions[i] = uic_radio_option(_ui, (UicWidgetSpec){
            .parent = _control, .bounds = {0, i * 20.0f, width, 16}, .label = labels[i]
        });
        if (!_radioOptions[i]) return nil;
        PrototypeRadioOption *option = [PrototypeRadioOption new];
        option.control = self;
        option.index = i;
        option.accessibilityParent = self;
        [children addObject:option];
    }
    _radioChildren = [children copy];
    [self setSelectedRadioIndex:selected];
    return self;
}

- (void)dealloc { uic_destroy(_ui); }
- (void)notify:(UicEvent)event {
    if (event.kind == UIC_BUTTON_INVOKED && _activate) _activate();
    if (event.kind == UIC_CHECKBOX_CHANGED && _changed) _changed(event.checked);
    if (event.kind == UIC_RADIO_CHANGED && _radioChanged) {
        _radioChanged(event.selected == _radioOptions[0] ? 0 : 1);
        if (self.isAccessibilityElement)
            NSAccessibilityPostNotification(self, NSAccessibilitySelectedChildrenChangedNotification);
    }
    self.needsDisplay = YES;
}
- (void)setChecked:(BOOL)checked {
    if (uic_checkbox_set(_ui, _control, checked)) self.needsDisplay = YES;
}
- (NSInteger)selectedRadioIndex {
    const UicId selected = uic_radio_selected(_ui, _control);
    return selected == UIC_NONE ? -1 : selected == _radioOptions[0] ? 0 : 1;
}
- (void)setSelectedRadioIndex:(NSInteger)index {
    if (index >= 0 && index < 2 && uic_radio_select(_ui, _control, _radioOptions[index])) self.needsDisplay = YES;
}
- (void)setRadioOptionAtIndex:(NSInteger)index enabled:(BOOL)enabled {
    if (index >= 0 && index < 2) uic_set_enabled(_ui, _radioOptions[index], enabled);
    self.needsDisplay = YES;
}
- (BOOL)radioInfoAtIndex:(NSInteger)index result:(UicWidgetInfo *)info {
    return index >= 0 && index < 2 && uic_widget_info(_ui, _radioOptions[index], info);
}
- (BOOL)activateRadioAtIndex:(NSInteger)index {
    return index >= 0 && index < 2 && uic_activate(_ui, _radioOptions[index]);
}
- (void)setControlEnabled:(BOOL)enabled {
    uic_set_enabled(_ui, _control, enabled);
    self.needsDisplay = YES;
}
- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent *)event { return YES; }
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)becomeFirstResponder {
    if (self.hidden) return NO;
    if (_role == UIC_RADIO_GROUP) {
        const auto selected = uic_radio_selected(_ui, _control);
        if (!selected || !uic_set_focus(_ui, selected)) {
            if (!uic_set_focus(_ui, _radioOptions[0]) && !uic_set_focus(_ui, _radioOptions[1])) return NO;
        }
    } else if (!uic_set_focus(_ui, _control)) return NO;
    self.needsDisplay = YES;
    return YES;
}
- (BOOL)resignFirstResponder {
    uic_cancel_input(_ui);
    uic_set_focus(_ui, UIC_NONE);
    self.needsDisplay = YES;
    return YES;
}

- (void)setHidden:(BOOL)hidden {
    [super setHidden:hidden];
    if (_ui) {
        uic_set_visible(_ui, _control, !hidden);
        if (hidden) uic_cancel_input(_ui);
    }
}

- (void)drawRect:(NSRect)dirty {
    const double scale = self.window ? self.window.backingScaleFactor : 1;
    CGImageRef image = nullptr;
    if (_role == UIC_RADIO_GROUP) {
        const desktop::sequence::Rect bounds{0, 0, static_cast<float>(NSWidth(self.bounds)),
                                             static_cast<float>(NSHeight(self.bounds))};
        if (_raster.update(static_cast<int>(bounds.width), static_cast<int>(bounds.height), scale, bounds,
                [&](Painter& painter) {
                    for (UicId id : _radioOptions) {
                        UicWidgetInfo info;
                        if (uic_widget_info(_ui, id, &info)) paintControl(painter, info, 11);
                    }
                })) image = _raster.copyImage(bounds);
    } else {
        UicWidgetInfo info;
        if (uic_widget_info(_ui, _control, &info)) image = copyControlImage(_raster, info, scale);
    }
    if (!image) return;
    CGContextRef context = NSGraphicsContext.currentContext.CGContext;
    CGContextSaveGState(context);
    CGContextTranslateCTM(context, 0, NSHeight(self.bounds));
    CGContextScaleCTM(context, 1, -1);
    CGContextDrawImage(context, NSRectToCGRect(self.bounds), image);
    CGContextRestoreGState(context);
    CGImageRelease(image);
}

- (BOOL)verifyClassicAppearance {
    if (_role == UIC_RADIO_GROUP) {
        UicWidgetInfo info;
        return uic_widget_info(_ui, _radioOptions[0], &info) && checkChoiceImages(info);
    }
    if (_role == UIC_CHECKBOX) {
        UicWidgetInfo info;
        return uic_widget_info(_ui, _control, &info) && checkChoiceImages(info);
    }
    Raster reference;
    const auto check = [&](const char* name, int scale, uint32_t face, uint32_t upper, uint32_t lower,
                           NSPoint* label = nullptr) {
        UicWidgetInfo info;
        return uic_widget_info(_ui, _control, &info)
            && checkButtonImage(reference, info, name, scale, face, upper, lower, label);
    };
    bool passed = true;
    for (int scale = 1; scale <= 2 && passed; ++scale) {
        uic_cancel_input(_ui);
        uic_set_focus(_ui, UIC_NONE);
        NSPoint normal, pressed;
        passed = check("normal", scale, 0xffededed, 0xffffffff, 0xff707070, &normal);
        uic_pointer(_ui, UIC_POINTER_MOVE, 12, 12);
        passed = passed && check("hovered", scale, 0xfff5f5f5, 0xffffffff, 0xff707070);
        uic_pointer(_ui, UIC_POINTER_DOWN, 12, 12);
        passed = passed && check("pressed", scale, 0xffdadada, 0xff777777, 0xffffffff, &pressed);
        if (passed && (pressed.x - normal.x != scale || pressed.y - normal.y != scale)) {
            std::fprintf(stderr, "Classic button label did not move 1 pt at %dx.\n", scale);
            passed = false;
        }
        uic_cancel_input(_ui);
        passed = passed && check("focused", scale, 0xffededed, 0xffffffff, 0xff707070);
        UicWidgetInfo focused;
        passed = passed && uic_widget_info(_ui, _control, &focused)
            && checkClippedButton(reference, focused, scale);
        uic_set_enabled(_ui, _control, false);
        passed = passed && check("disabled", scale, 0xffededed, 0xffffffff, 0xff707070);
        uic_set_enabled(_ui, _control, true);
    }
    return passed;
}

- (void)dispatchPointer:(UicPointer)kind event:(NSEvent *)event {
    if (self.hidden || !self.window || event.windowNumber != self.window.windowNumber) return;
    const NSPoint point = [self convertPoint:event.locationInWindow fromView:nil];
    uic_pointer(_ui, kind, point.x, point.y);
    self.needsDisplay = YES;
}
- (void)mouseDown:(NSEvent *)event {
    [self.window makeFirstResponder:self];
    [self dispatchPointer:UIC_POINTER_DOWN event:event];
}
- (void)mouseEntered:(NSEvent *)event { [self dispatchPointer:UIC_POINTER_MOVE event:event]; }
- (void)mouseMoved:(NSEvent *)event { [self dispatchPointer:UIC_POINTER_MOVE event:event]; }
- (void)mouseExited:(NSEvent *)event { [self dispatchPointer:UIC_POINTER_LEAVE event:event]; }
- (void)mouseDragged:(NSEvent *)event { [self dispatchPointer:UIC_POINTER_MOVE event:event]; }
- (void)mouseUp:(NSEvent *)event { [self dispatchPointer:UIC_POINTER_UP event:event]; }

- (BOOL)dispatchKey:(NSEvent *)event down:(BOOL)down {
    if (self.hidden || !self.window || event.windowNumber != self.window.windowNumber) return NO;
    UicKey key;
    switch (event.keyCode) {
        case 49: key = UIC_KEY_SPACE; break;
        case 36: case 76: key = UIC_KEY_ENTER; break;
        case 53: key = UIC_KEY_ESCAPE; break;
        case 123: key = UIC_KEY_LEFT; break;
        case 124: key = UIC_KEY_RIGHT; break;
        case 125: key = UIC_KEY_DOWN; break;
        case 126: key = UIC_KEY_UP; break;
        default: return NO;
    }
    const BOOL handled = uic_key(_ui, key, down, event.isARepeat);
    self.needsDisplay = YES;
    return handled;
}
- (void)keyDown:(NSEvent *)event {
    if (![self dispatchKey:event down:YES]) [super keyDown:event];
    else if (event.keyCode == 53 && _cancel) _cancel();
}
- (void)keyUp:(NSEvent *)event {
    if (![self dispatchKey:event down:NO]) [super keyUp:event];
}

- (BOOL)isAccessibilityElement { return !self.hidden && self.window != nil; }
- (NSString *)accessibilityRole {
    if (_role == UIC_RADIO_GROUP) return NSAccessibilityRadioGroupRole;
    return _role == UIC_CHECKBOX ? NSAccessibilityCheckBoxRole : NSAccessibilityButtonRole;
}
- (NSArray *)accessibilityChildren {
    return _role == UIC_RADIO_GROUP ? _radioChildren : [super accessibilityChildren];
}
- (NSArray *)accessibilitySelectedChildren {
    if (_role != UIC_RADIO_GROUP) return [super accessibilitySelectedChildren];
    const NSInteger index = self.selectedRadioIndex;
    return index >= 0 ? @[_radioChildren[index]] : @[];
}
- (id)accessibilityFocusedUIElement {
    if (_role == UIC_RADIO_GROUP)
        for (PrototypeRadioOption *option in _radioChildren)
            if (option.isAccessibilityFocused) return option;
    return [super accessibilityFocusedUIElement];
}
- (BOOL)isAccessibilityEnabled {
    UicWidgetInfo info;
    return uic_widget_info(_ui, _control, &info) && info.entry.enabled;
}
- (id)accessibilityValue {
    bool checked;
    return uic_checkbox_get(_ui, _control, &checked) ? @(checked ? 1 : 0) : nil;
}
- (NSString *)accessibilityLabel {
    UicWidgetInfo info;
    return uic_widget_info(_ui, _control, &info) && info.entry.label
        ? [NSString stringWithUTF8String:info.entry.label] : nil;
}
- (BOOL)accessibilityPerformPress {
    return self.isAccessibilityElement && uic_activate(_ui, _control);
}
@end
