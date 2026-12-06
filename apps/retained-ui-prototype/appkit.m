#import <AppKit/AppKit.h>

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <windowhost/macos.h>

#include "reskia_painter.h"
#include "menu_accessibility.h"
#include "project_menu_painter.h"
#ifdef RETAINED_UI_EXTERNAL_LIBRARIES
#include "classic_control.h"
#endif

@class DemoView;

@interface PopupView : NSView
@property(nonatomic, weak) DemoView *host;
@end

@interface DemoView : NSView <NSMenuDelegate>
- (void)paintOverlay:(BOOL)overlay;
- (void)mouse:(UiPointer)kind event:(NSEvent *)event;
- (BOOL)verifyWithMenu:(NSMenu *)nativeMenu;
- (BOOL)verifyAccessibility;
- (BOOL)verifyPresentationRecovery;
- (BOOL)verifyWindowEventIsolationFrom:(NSInteger)oldWindow;
- (BOOL)useProjectTreeInJapanese:(BOOL)japanese;
- (BOOL)verifySortTreeInJapanese:(BOOL)japanese;
- (void)showFirstTrack:(id)sender;
- (void)showLastTrack:(id)sender;
- (BOOL)pressAccessibleMenuItem:(UiId)item;
- (BOOL)willRestoreEditor;
- (BOOL)focusEditor;
- (BOOL)editorFocused;
- (BOOL)menuSurfaceHidden;
- (BOOL)fieldCanReceivePointer;
- (BOOL)openTestSubmenu;
- (void)dismissForInactiveWindow;
@end

@implementation PopupView
- (BOOL)isFlipped { return YES; }
- (void)drawRect:(NSRect)dirty { [self.host paintOverlay:YES]; }
- (void)mouseDown:(NSEvent *)event { [self.host mouse:UI_PRESS event:event]; }
- (void)mouseUp:(NSEvent *)event { [self.host mouse:UI_RELEASE event:event]; }
- (void)mouseMoved:(NSEvent *)event { [self.host mouse:UI_MOVE event:event]; }
- (void)mouseDragged:(NSEvent *)event { [self.host mouse:UI_MOVE event:event]; }
- (void)rightMouseDown:(NSEvent *)event { [self.host rightMouseDown:event]; }
- (void)scrollWheel:(NSEvent *)event { [self.host scrollWheel:event]; }
@end

static UiEntry element(const Scene *scene, UiId id)
{
    UiFrame frame;
    ui_frame(scene->ui, &frame);
    for (size_t i = 0; i < frame.count; ++i)
        if (frame.entries[i].id == id) return frame.entries[i];
    return (UiEntry){0};
}

@implementation DemoView {
    Scene _scene;
    ReskiaPainter *_painter;
    ProjectMenuPainter *_projectMenuPainter;
    NSTextField *_field;
    PopupView *_popup;
    NSTrackingArea *_tracking;
    id _resignObserver;
    RetainedMenuAccessibility *_menuAccessibility;
    BOOL _restoreTextFocus;
    CGImageRef _baseImage, _overlayImage;
    NSSize _presentedSize;
    CGFloat _presentedScale;
    BOOL _sceneInputReady, _retryPending, _failNextBase, _failNextOverlay;
    NSUInteger _attachment;
}

- (instancetype)initWithFrame:(NSRect)frame {
    self = [super initWithFrame:frame];
    if (!self || !scene_create(&_scene, frame.size.width, frame.size.height)) return nil;
    _painter = reskia_painter_create();
    _projectMenuPainter = project_menu_painter_create();
    if (!_painter || !_projectMenuPainter) return nil;

    _field = [[NSTextField alloc] initWithFrame:NSZeroRect];
    _field.stringValue = @"Marker name";
    _field.accessibilityLabel = @"Marker name";
    [self addSubview:_field];
    _popup = [[PopupView alloc] initWithFrame:self.bounds];
    _popup.host = self;
    _popup.hidden = YES;
    [self addSubview:_popup positioned:NSWindowAbove relativeTo:_field];
    __weak DemoView *weakView = self;
    _menuAccessibility = [[RetainedMenuAccessibility alloc] initWithHost:self
        press:^BOOL(UiId item) { return [weakView pressAccessibleMenuItem:item]; }];
    [self layout];
    return self;
}

- (void)dealloc {
    if (_resignObserver) [[NSNotificationCenter defaultCenter] removeObserver:_resignObserver];
    if (_baseImage) CGImageRelease(_baseImage);
    if (_overlayImage) CGImageRelease(_overlayImage);
    reskia_painter_destroy(_painter);
    project_menu_painter_destroy(_projectMenuPainter);
    scene_destroy(&_scene);
}

- (BOOL)isFlipped { return YES; }
- (BOOL)isOpaque { return YES; }
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)isAccessibilityElement { return YES; }
- (NSString *)accessibilityRole { return NSAccessibilityGroupRole; }
- (NSString *)accessibilityLabel { return @"Track workspace"; }
- (NSArray *)accessibilityChildren {
    if (![self canDispatchSceneInput]) return @[];
    if (_menuAccessibility.root) return @[_menuAccessibility.root];
    return _field ? @[_field] : @[];
}
- (id)accessibilityFocusedUIElement {
    if (![self canDispatchSceneInput]) return nil;
    return _menuAccessibility.focused ?: [super accessibilityFocusedUIElement];
}
- (id)accessibilityHitTest:(NSPoint)screenPoint {
    if (![self canDispatchSceneInput]) return nil;
    if (!_menuAccessibility.root) return [super accessibilityHitTest:screenPoint];
    const NSPoint point = [self convertPoint:[self.window convertPointFromScreen:screenPoint] fromView:nil];
    return [_menuAccessibility elementFor:ui_hit(_scene.ui, point.x, point.y)] ?: _menuAccessibility.root;
}

- (BOOL)pressAccessibleMenuItem:(UiId)item {
    if (![self canDispatchSceneInput]) return NO;
    const unsigned before = ui_popup_count(_scene.ui);
    UiId activated;
    if (!ui_press_menu_item(_scene.ui, item, &activated)) return NO;
    scene_perform(&_scene, activated);
    [self refreshFrom:before];
    return YES;
}

- (void)viewDidMoveToWindow {
    [super viewDidMoveToWindow];
    ++_attachment;
    _retryPending = NO;
    if (_resignObserver) {
        [[NSNotificationCenter defaultCenter] removeObserver:_resignObserver];
        _resignObserver = nil;
    }
    [self invalidatePresentation];
    if (!self.window) return;
    [self layout];
    __weak DemoView *weakView = self;
    _resignObserver = [[NSNotificationCenter defaultCenter] addObserverForName:NSWindowDidResignKeyNotification
        object:self.window queue:nil usingBlock:^(NSNotification *note) { [weakView dismissForInactiveWindow]; }];
}

- (void)dismissForInactiveWindow {
    if (!_scene.ui) return;
    const unsigned before = ui_popup_count(_scene.ui);
    _restoreTextFocus = NO;
    ui_close_menus(_scene.ui);
    ui_cancel_pointer(_scene.ui);
    [self refreshFrom:before];
}

- (BOOL)editorFocused {
    return _field.currentEditor && self.window.firstResponder == _field.currentEditor;
}

- (BOOL)willRestoreEditor { return _restoreTextFocus || [self editorFocused]; }
- (BOOL)focusEditor { return [self.window makeFirstResponder:_field] && [self editorFocused]; }
- (BOOL)menuSurfaceHidden { return _popup.hidden; }

- (void)viewDidChangeBackingProperties {
    [super viewDidChangeBackingProperties];
    if (_scene.ui) [self refreshFrom:ui_popup_count(_scene.ui)];
}

- (void)layout {
    [super layout];
    if (!_scene.ui) return;
    [self refreshFrom:ui_popup_count(_scene.ui)];
}

- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    self.needsLayout = YES;
}

- (void)updateTrackingAreas {
    if (_tracking) [self removeTrackingArea:_tracking];
    _tracking = [[NSTrackingArea alloc] initWithRect:NSZeroRect
        options:NSTrackingActiveInKeyWindow | NSTrackingMouseMoved | NSTrackingMouseEnteredAndExited
            | NSTrackingInVisibleRect owner:self userInfo:nil];
    [self addTrackingArea:_tracking];
    [super updateTrackingAreas];
}

- (void)drawRect:(NSRect)dirty { [self paintOverlay:NO]; }

- (void)paintOverlay:(BOOL)overlay {
    CGImageRef image = overlay ? _overlayImage : _baseImage;
    if (!image || ![self matchesPresentedGeometry]) {
        if (!overlay) {
            [NSColor.windowBackgroundColor setFill];
            NSRectFill(self.bounds);
        }
        return;
    }
    CGContextRef context = NSGraphicsContext.currentContext.CGContext;
    CGContextSaveGState(context);
    CGContextTranslateCTM(context, 0, NSHeight(self.bounds));
    CGContextScaleCTM(context, 1, -1);
    CGContextDrawImage(context, NSRectToCGRect(self.bounds), image);
    CGContextRestoreGState(context);
}

- (CGFloat)backingScale { return self.window ? self.window.backingScaleFactor : 1; }

- (BOOL)matchesPresentedGeometry {
    return _baseImage && NSEqualSizes(_presentedSize, self.bounds.size)
        && _presentedScale == [self backingScale];
}

- (BOOL)canDispatchSceneInput { return _sceneInputReady && [self matchesPresentedGeometry]; }

- (BOOL)acceptsSceneEvent:(NSEvent *)event {
    return self.window && event.windowNumber == self.window.windowNumber && [self canDispatchSceneInput];
}

- (NSView *)hitTest:(NSPoint)point {
    NSView *hit = [super hitTest:point];
    return hit && ![self canDispatchSceneInput] ? self : hit;
}

- (CGImageRef)renderFrame:(const UiFrame *)frame overlay:(BOOL)overlay scale:(CGFloat)scale CF_RETURNS_RETAINED {
    if (overlay && _scene.project_tree) {
        for (size_t i = 0; i < frame->count; ++i)
            if (frame->entries[i].id == _scene.project_menu && frame->entries[i].layer == 1)
                return project_menu_image(_projectMenuPainter, frame,
                    (UiRect){0, 0, NSWidth(self.bounds), NSHeight(self.bounds)}, scale);
    }
    RasterImage raster;
    if (!reskia_painter_render(_painter, frame, overlay, (int)ceil(NSWidth(self.bounds) * scale),
                              (int)ceil(NSHeight(self.bounds) * scale), scale, &raster)) return NULL;
    NSData *data = [NSData dataWithBytes:raster.bytes length:raster.stride * (size_t)raster.height];
    CGDataProviderRef provider = CGDataProviderCreateWithCFData((__bridge CFDataRef)data);
    CGColorSpaceRef color = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGImageRef image = provider && color ? CGImageCreate(raster.width, raster.height, 8, 32, raster.stride, color,
        kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big, provider, NULL, false, kCGRenderingIntentDefault) : NULL;
    if (color) CGColorSpaceRelease(color);
    if (provider) CGDataProviderRelease(provider);
    return image;
}

- (void)invalidatePresentation {
    _sceneInputReady = NO;
    if (_baseImage) CGImageRelease(_baseImage);
    if (_overlayImage) CGImageRelease(_overlayImage);
    _baseImage = _overlayImage = NULL;
    ui_close_menus(_scene.ui);
    ui_cancel_pointer(_scene.ui);
    _popup.hidden = YES;
    _field.hidden = YES;
    [_menuAccessibility updateFromFrame:NULL];
    self.needsDisplay = YES;
}

- (BOOL)presentFrom:(unsigned)previousDepth {
    _sceneInputReady = NO;
    const NSSize size = self.bounds.size;
    const CGFloat scale = [self backingScale];
    const BOOL layoutOK = scene_resize(&_scene, size.width, size.height);
    const unsigned depth = ui_popup_count(_scene.ui);
    UiFrame frame;
    if (layoutOK) ui_frame(_scene.ui, &frame);
    CGImageRef base = layoutOK && !_failNextBase ? [self renderFrame:&frame overlay:NO scale:scale] : NULL;
    _failNextBase = NO;
    CGImageRef overlay = NULL;
    if (base && depth) {
        if (!_failNextOverlay) overlay = [self renderFrame:&frame overlay:YES scale:scale];
        _failNextOverlay = NO;
    }
    if (!base || (depth && !overlay)) {
        if (base) CGImageRelease(base);
        ui_cancel_pointer(_scene.ui);
        [_menuAccessibility updateFromFrame:NULL];
        if (![self matchesPresentedGeometry]) [self invalidatePresentation];
        return NO;
    }

    if (_baseImage) CGImageRelease(_baseImage);
    if (_overlayImage) CGImageRelease(_overlayImage);
    _baseImage = base;
    _overlayImage = overlay;
    _presentedSize = size;
    _presentedScale = scale;
    for (size_t i = 0; i < frame.count; ++i) {
        if (frame.entries[i].id != _scene.field) continue;
        const UiRect bounds = frame.entries[i].bounds;
        _field.frame = NSMakeRect(bounds.x, bounds.y, bounds.width, bounds.height);
        break;
    }
    _field.hidden = NO;
    _popup.frame = self.bounds;
    _popup.hidden = depth == 0;
    self.needsDisplay = YES;
    _popup.needsDisplay = YES;
    _sceneInputReady = YES;
    [_menuAccessibility updateFromFrame:&frame];
    if (previousDepth && !depth && _restoreTextFocus) {
        _restoreTextFocus = NO;
        if ([self.window makeFirstResponder:_field] && self.window.isKeyWindow)
            NSAccessibilityPostNotification(_field, NSAccessibilityFocusedUIElementChangedNotification);
    }
    return YES;
}

- (void)refreshFrom:(unsigned)previousDepth {
    if ([self presentFrom:previousDepth] || _retryPending || !self.window) return;
    _retryPending = YES;
    const NSUInteger attachment = _attachment;
    __weak DemoView *weakView = self;
    dispatch_async(dispatch_get_main_queue(), ^{
        DemoView *view = weakView;
        if (!view || view->_attachment != attachment) return;
        view->_retryPending = NO;
        if (![view canDispatchSceneInput]) [view presentFrom:previousDepth];
    });
}

- (void)takeFocus {
    _restoreTextFocus = [_field currentEditor] != nil && self.window.firstResponder == [_field currentEditor];
    [self.window makeFirstResponder:self];
}

- (void)mouse:(UiPointer)kind event:(NSEvent *)event {
    if (![self acceptsSceneEvent:event]) return;
    const unsigned before = ui_popup_count(_scene.ui);
    if (!before && kind == UI_PRESS) [self takeFocus];
    const NSPoint point = [self convertPoint:event.locationInWindow fromView:nil];
    scene_perform(&_scene, ui_pointer(_scene.ui, kind, point.x, point.y));
    [self refreshFrom:before];
}

- (void)mouseDown:(NSEvent *)event { [self mouse:UI_PRESS event:event]; }
- (void)mouseUp:(NSEvent *)event { [self mouse:UI_RELEASE event:event]; }
- (void)mouseMoved:(NSEvent *)event { [self mouse:UI_MOVE event:event]; }
- (void)mouseDragged:(NSEvent *)event { [self mouse:UI_MOVE event:event]; }
- (void)mouseExited:(NSEvent *)event { [self mouse:UI_LEAVE event:event]; }

- (void)rightMouseDown:(NSEvent *)event {
    if (![self acceptsSceneEvent:event]) return;
    const NSPoint point = [self convertPoint:event.locationInWindow fromView:nil];
    const unsigned before = ui_popup_count(_scene.ui);
    if (before) ui_close_menus(_scene.ui);
    else if (scene_context_menu(&_scene, point.x, point.y)) [self takeFocus];
    [self refreshFrom:before];
}

- (void)scrollWheel:(NSEvent *)event {
    if (![self acceptsSceneEvent:event]) return;
    const NSPoint point = [self convertPoint:event.locationInWindow fromView:nil];
    if (ui_contains(element(&_scene, _scene.viewport).clip, point.x, point.y)) {
        scene_scroll(&_scene, event.scrollingDeltaY * (event.hasPreciseScrollingDeltas ? -1 : -14));
        [self refreshFrom:ui_popup_count(_scene.ui)];
    }
}

- (void)keyDown:(NSEvent *)event {
    if (![self acceptsSceneEvent:event]) return;
    const unsigned before = ui_popup_count(_scene.ui);
    NSString *characters = event.charactersIgnoringModifiers;
    if ((event.modifierFlags & NSEventModifierFlagShift) && characters.length == 1
        && [characters characterAtIndex:0] == NSF10FunctionKey) {
        if (scene_keyboard_context_menu(&_scene)) [self refreshFrom:before];
        return;
    }
    UiKey key;
    switch (event.keyCode) {
        case 48: key = (event.modifierFlags & NSEventModifierFlagShift) ? UI_BACK_TAB : UI_TAB; break;
        case 125: key = UI_DOWN; break;
        case 126: key = UI_UP; break;
        case 123: key = UI_LEFT; break;
        case 124: key = UI_RIGHT; break;
        case 36: case 49: case 76: key = UI_ENTER; break;
        case 53: key = UI_ESCAPE; break;
        default: [super keyDown:event]; return;
    }
    scene_perform(&_scene, ui_key(_scene.ui, key));
    [self refreshFrom:before];
}

- (void)menuWillOpen:(NSMenu *)menu {
    const unsigned before = ui_popup_count(_scene.ui);
    ui_close_menus(_scene.ui);
    [self refreshFrom:before];
}

- (void)showFirstTrack:(id)sender {
    scene_perform(&_scene, _scene.first_track);
    [self refreshFrom:0];
}

- (void)showLastTrack:(id)sender {
    scene_perform(&_scene, _scene.last_track);
    [self refreshFrom:0];
}

- (NSView *)hitAt:(NSPoint)point {
    return [self hitTest:[self convertPoint:point toView:self.superview]];
}

- (BOOL)fieldCanReceivePointer {
    const NSPoint point = NSMakePoint(NSMidX(_field.frame), NSMidY(_field.frame));
    NSView *target = [self hitAt:point];
    return target == _field || [target isDescendantOf:_field];
}

- (BOOL)verifyOverlayPixelAt:(NSPoint)point alpha:(uint8_t)alpha {
    UiFrame frame;
    ui_frame(_scene.ui, &frame);
    for (int scale = 1; scale <= 2; ++scale) {
        RasterImage raster;
        const int width = (int)ceil(_scene.width * scale), height = (int)ceil(_scene.height * scale);
        if (!reskia_painter_render(_painter, &frame, true, width, height, scale, &raster)) {
            fprintf(stderr, "Could not render the overlay at %dx.\n", scale);
            return NO;
        }
        const uint8_t *pixel = raster.bytes + (size_t)(point.y * scale) * raster.stride
            + (size_t)(point.x * scale) * 4;
        if (pixel[3] != alpha || raster.bytes[3] != 0) {
            fprintf(stderr, "Overlay alpha at %dx: point=%u (expected %u), corner=%u\n",
                    scale, pixel[3], alpha, raster.bytes[3]);
            return NO;
        }
    }
    return YES;
}

- (BOOL)verifyOverlayAt:(NSPoint)overlap {
    NSView *target = [self hitAt:overlap];
    if (target != _popup || ui_hit(_scene.ui, overlap.x, overlap.y) != _scene.overwrite) {
        fprintf(stderr, "Open AppKit hit: %s; UI target: %u\n",
                NSStringFromClass(target.class).UTF8String ?: "none", ui_hit(_scene.ui, overlap.x, overlap.y));
        return NO;
    }
    return [self verifyOverlayPixelAt:overlap alpha:255];
}

- (void)clickAt:(NSPoint)point {
    const NSPoint location = [self convertPoint:point toView:nil];
    NSView *receiver = [self hitAt:point];
    [receiver mouseDown:[NSEvent mouseEventWithType:NSEventTypeLeftMouseDown location:location
        modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil
        eventNumber:1 clickCount:1 pressure:1]];
    [receiver mouseUp:[NSEvent mouseEventWithType:NSEventTypeLeftMouseUp location:location
        modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil
        eventNumber:2 clickCount:1 pressure:0]];
}

- (BOOL)openTestSubmenu {
    [self layoutSubtreeIfNeeded];
    const UiRect action = element(&_scene, _scene.actions).bounds;
    [self clickAt:NSMakePoint(action.x + 12, action.y + 12)];
    ui_key(_scene.ui, UI_DOWN);
    ui_key(_scene.ui, UI_RIGHT);
    [self refreshFrom:1];
    return ui_popup_count(_scene.ui) == 2 && !_popup.hidden;
}

#define VERIFY(condition) do { if (!(condition)) { \
    fprintf(stderr, "AppKit smoke line %d: %s\n", __LINE__, #condition); return NO; \
} } while (0)

- (BOOL)useProjectTreeInJapanese:(BOOL)japanese {
    const unsigned depth = ui_popup_count(_scene.ui);
    if (!scene_use_project_tree(&_scene, japanese)) return NO;
    scene_measure_project_menus(&_scene, project_menu_measure);
    [self refreshFrom:depth];
    return [self canDispatchSceneInput];
}

- (void)projectTreeKey:(unsigned short)key character:(unichar)character modifiers:(NSEventModifierFlags)flags {
    NSString *text = [NSString stringWithFormat:@"%C", character];
    [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:flags
        timestamp:0 windowNumber:self.window.windowNumber context:nil characters:text
        charactersIgnoringModifiers:text isARepeat:NO keyCode:key]];
}

- (BOOL)focusSortTreeItem {
    for (unsigned i = 0; i < SCENE_PROJECT_ITEMS && ui_focus(_scene.ui) != _scene.sort_item; ++i)
        ui_key(_scene.ui, UI_DOWN);
    return ui_focus(_scene.ui) == _scene.sort_item;
}

static BOOL same_menu_pixel(NSData *data, size_t stride, int x, int y, unsigned rgb) {
    const uint8_t *pixel = (const uint8_t *)data.bytes + (size_t)y * stride + (size_t)x * 4;
    const unsigned actual = ((unsigned)pixel[0] << 16) | ((unsigned)pixel[1] << 8) | pixel[2];
    return actual == rgb && pixel[3] == 255;
}

static BOOL menu_label_ink(NSData *data, size_t stride, int x, int y, unsigned rgb) {
    const uint8_t *pixel = (const uint8_t *)data.bytes + (size_t)y * stride + (size_t)x * 4;
    // Glyph edges can blend with the full-coverage row background.
    return pixel[3] == 255 && abs(pixel[0] - (int)(rgb >> 16)) <= 32
        && abs(pixel[1] - (int)((rgb >> 8) & 255)) <= 32 && abs(pixel[2] - (int)(rgb & 255)) <= 32;
}

- (BOOL)verifyProjectMenuPixels:(UiRect)panel row:(UiEntry)row foreground:(unsigned)ink background:(unsigned)background {
    UiFrame frame;
    ui_frame(_scene.ui, &frame);
    for (int scale = 1; scale <= 2; ++scale) {
        CGImageRef image = project_menu_image(_projectMenuPainter, &frame, panel, scale);
        VERIFY(image);
        const size_t width = CGImageGetWidth(image), height = CGImageGetHeight(image);
        const size_t stride = CGImageGetBytesPerRow(image);
        NSData *bitmap = CFBridgingRelease(CGDataProviderCopyData(CGImageGetDataProvider(image)));
        CGImageRelease(image);
        VERIFY(width == (size_t)(panel.width * scale) && height == (size_t)(panel.height * scale));
        VERIFY(bitmap.length == stride * height && stride == width * 4);
        VERIFY(same_menu_pixel(bitmap, stride, 0, 0, 0xa0a0a0));
        const int top = (int)(row.bounds.y - panel.y) * scale;
        const int left = (int)(row.bounds.x - panel.x) * scale;
        VERIFY(same_menu_pixel(bitmap, stride, left + scale, top + 2 * scale, background));
        BOOL hasLabelInk = NO;
        for (int y = top + scale; y < top + 16 * scale && !hasLabelInk; ++y)
            for (int x = left + 18 * scale; x < (int)width - 14 * scale && !hasLabelInk; ++x)
                hasLabelInk = menu_label_ink(bitmap, stride, x, y, ink);
        VERIFY(hasLabelInk);
    }
    return YES;
}

- (BOOL)verifySortTreeInJapanese:(BOOL)japanese {
    VERIFY([self useProjectTreeInJapanese:japanese]);
    const UiId row = _scene.tracks[6]; // DenseStrips.sgp moves from second to last.
    const UiRect initial = element(&_scene, row).clip;
    VERIFY(initial.width > 0 && initial.height > 0);
    const NSPoint context = NSMakePoint(initial.x + initial.width - 5, initial.y + initial.height / 2);
    [self rightMouseDown:[NSEvent mouseEventWithType:NSEventTypeRightMouseDown
        location:[self convertPoint:context toView:nil] modifierFlags:0 timestamp:0
        windowNumber:self.window.windowNumber context:nil eventNumber:1 clickCount:1 pressure:1]];
    NSAccessibilityElement *sort = [_menuAccessibility elementFor:_scene.sort_item];
    VERIFY(sort.isAccessibilityElement
        && [sort.accessibilityLabel isEqualToString:japanese ? @"ツリーを並べ替え" : @"Sort Tree"]);
    const NSArray *children = _menuAccessibility.root.accessibilityChildren;
    VERIFY(children.count == 12 && children[10] == sort);
    NSAccessibilityElement *paste = [_menuAccessibility elementFor:_scene.paste_item];
    VERIFY(paste.isAccessibilityElement && !paste.isAccessibilityEnabled && ![paste accessibilityPerformPress]);
    const UiEntry separator = element(&_scene, _scene.project_items[2]);
    VERIFY(separator.role == UI_MENU_SEPARATOR && separator.bounds.height == 9);
    VERIFY(ui_hit(_scene.ui, separator.clip.x + 5, separator.clip.y + 5) == separator.id);
    VERIFY([self verifyProjectMenuPixels:element(&_scene, _scene.project_menu).bounds
        row:element(&_scene, _scene.paste_item) foreground:0x808080 background:0xffffff]);
    VERIFY(!_menuAccessibility.focused || !_menuAccessibility.focused.isAccessibilityExpanded);
    VERIFY([self focusSortTreeItem]);
    [self projectTreeKey:124 character:NSRightArrowFunctionKey modifiers:0];
    const UiRect rootPanel = element(&_scene, _scene.project_menu).bounds;
    const UiRect childPanel = element(&_scene, _scene.sort_panel).bounds;
    printf("Project Tree menu width comparison: root=%.0f child=%.0f (Japanese=%d)\n",
           rootPanel.width, childPanel.width, japanese);
    VERIFY(rootPanel.height == 269 && childPanel.height == 53);
    // The December 3 product capture predates this build. Allow one caption em in the recorded widths.
    VERIFY(fabs(rootPanel.width - (japanese ? 193 : 216)) <= 12
        && fabs(childPanel.width - (japanese ? 124 : 97)) <= 12);
    const UiRect anchor = element(&_scene, _scene.sort_item).clip;
    const BOOL fitsRight = anchor.x + anchor.width + childPanel.width <= _scene.width;
    const float adjacent = fitsRight ? anchor.x + anchor.width : anchor.x - childPanel.width;
    if (japanese) VERIFY(!fitsRight);
    VERIFY(childPanel.x == fmax(0, adjacent));
    VERIFY(childPanel.width == element(&_scene, _scene.sort_panel).clip.width);
    VERIFY([self verifyProjectMenuPixels:rootPanel row:element(&_scene, _scene.sort_item)
        foreground:0xffffff background:0x2d91e8]);
    VERIFY([self verifyProjectMenuPixels:childPanel row:element(&_scene, _scene.sort_choices[SCENE_SORT_FILENAME])
        foreground:0xffffff background:0x2d91e8]);
    NSAccessibilityElement *filename = [_menuAccessibility elementFor:_scene.sort_choices[SCENE_SORT_FILENAME]];
    VERIFY([filename.accessibilityValue isEqual:@1] && filename.isAccessibilityFocused);
    const UiRect clip = element(&_scene, _scene.sort_choices[SCENE_SORT_FILENAME]).clip;
    const NSRect rowFrame = NSMakeRect(clip.x, clip.y, clip.width, clip.height);
    const NSRect screenFrame = [self.window convertRectToScreen:[self convertRect:rowFrame toView:nil]];
    const NSPoint rowCenter = NSMakePoint(NSMidX(rowFrame), NSMidY(rowFrame));
    VERIFY(ui_hit(_scene.ui, rowCenter.x, rowCenter.y) == _scene.sort_choices[SCENE_SORT_FILENAME]);
    VERIFY([self hitAt:rowCenter] == _popup && NSEqualRects(filename.accessibilityFrame, screenFrame));
    if (japanese) {
        VERIFY(reskia_painter_has_glyphs(_painter, element(&_scene, _scene.sort_item).text));
        for (unsigned i = 0; i < SCENE_SORT_COUNT; ++i)
            VERIFY(reskia_painter_has_glyphs(_painter, element(&_scene, _scene.sort_choices[i]).text));
    }
    [self projectTreeKey:53 character:0x1b modifiers:0];
    VERIFY(!filename.isAccessibilityElement && sort.isAccessibilityFocused);
    [self projectTreeKey:53 character:0x1b modifiers:0];
    VERIFY(_popup.hidden && ui_focus(_scene.ui) == row && !sort.isAccessibilityElement);

    [self projectTreeKey:109 character:NSF10FunctionKey modifiers:NSEventModifierFlagShift];
    VERIFY([[_menuAccessibility elementFor:_scene.sort_item] accessibilityPerformShowMenu]);
    NSAccessibilityElement *size = [_menuAccessibility elementFor:_scene.sort_choices[SCENE_SORT_SIZE]];
    VERIFY([size.accessibilityLabel isEqualToString:japanese ? @"ファイルサイズ順" : @"by File Size"]);
    VERIFY([size accessibilityPerformPress] && _scene.sort == SCENE_SORT_SIZE);
    VERIFY(_popup.hidden && _scene.row_order[SCENE_PROJECT_ROWS - 1] == 6 && ui_focus(_scene.ui) == row);
    VERIFY(element(&_scene, row).clip.height > 0 && strcmp(element(&_scene, row).text, "DenseStrips.sgp") == 0);
    [self projectTreeKey:109 character:NSF10FunctionKey modifiers:NSEventModifierFlagShift];
    VERIFY([[_menuAccessibility elementFor:_scene.sort_item] accessibilityPerformShowMenu]);
    size = [_menuAccessibility elementFor:_scene.sort_choices[SCENE_SORT_SIZE]];
    VERIFY([size.accessibilityValue isEqual:@1]);

    const UiId newRow = scene_replace_project_row(&_scene, row);
    VERIFY(newRow > row && ui_popup_count(_scene.ui) == 0 && ui_focus(_scene.ui) == UI_NONE);
    // Publish the replacement menu directly, with no intermediate empty frame.
    VERIFY(ui_context_menu_at_owner(_scene.ui, newRow, _scene.project_menu));
    VERIFY([self focusSortTreeItem]);
    VERIFY(ui_key(_scene.ui, UI_RIGHT) == UI_NONE && ui_popup_count(_scene.ui) == 2);
    [self refreshFrom:0];
    VERIFY(!size.isAccessibilityElement && ![size accessibilityPerformPress]);
    VERIFY([[_menuAccessibility elementFor:_scene.sort_choices[SCENE_SORT_FILENAME]] accessibilityPerformPress]);
    VERIFY(_popup.hidden && ui_focus(_scene.ui) == newRow && _scene.sort == SCENE_SORT_FILENAME);
    VERIFY(_scene.row_order[1] == 6);
    return YES;
}

- (BOOL)verifyPresentationRecovery {
    VERIFY([self focusEditor] && [self openTestSubmenu]);
    NSAccessibilityElement *beforeFailure = [_menuAccessibility elementFor:_scene.overwrite];
    CGImageRef base = _baseImage, overlay = _overlayImage;
    VERIFY(base && overlay && beforeFailure.isAccessibilityElement);
    _failNextOverlay = YES;
    VERIFY(![self presentFrom:2]);
    VERIFY(_baseImage == base && _overlayImage == overlay && !_popup.hidden);
    VERIFY(![self canDispatchSceneInput] && !_menuAccessibility.root);
    VERIFY(![beforeFailure accessibilityPerformPress] && ![self fieldCanReceivePointer]);
    [self rightClickInListFromWindow:self.window.windowNumber];
    VERIFY(ui_popup_count(_scene.ui) == 2);
    VERIFY([self presentFrom:2] && [self canDispatchSceneInput] && !_popup.hidden);
    VERIFY([_menuAccessibility elementFor:_scene.overwrite].isAccessibilityElement);

    beforeFailure = [_menuAccessibility elementFor:_scene.overwrite];
    const NSSize size = self.bounds.size;
    _failNextOverlay = YES;
    [self setFrameSize:NSMakeSize(size.width + 86, size.height + 12)];
    VERIFY(![self presentFrom:2]);
    VERIFY(!_baseImage && !_overlayImage && _popup.hidden && _field.hidden);
    VERIFY(ui_popup_count(_scene.ui) == 0 && ![self canDispatchSceneInput]);
    VERIFY(!beforeFailure.isAccessibilityElement && ![beforeFailure accessibilityPerformPress]);
    VERIFY([self presentFrom:2] && [self canDispatchSceneInput]);
    VERIFY(!_field.hidden && _popup.hidden && [self editorFocused]);
    [self setFrameSize:size];
    [self invalidatePresentation];
    _failNextBase = YES;
    VERIFY(![self presentFrom:0]);
    VERIFY(!_baseImage && _field.hidden && ![self canDispatchSceneInput]);
    VERIFY([self presentFrom:0] && !_field.hidden && [self canDispatchSceneInput]);
    return YES;
}

- (void)rightClickInListFromWindow:(NSInteger)windowNumber {
    const UiRect list = element(&_scene, _scene.viewport).clip;
    const NSPoint point = NSMakePoint(list.x + 10, list.y + 6);
    [self rightMouseDown:[NSEvent mouseEventWithType:NSEventTypeRightMouseDown
        location:[self convertPoint:point toView:nil] modifierFlags:0 timestamp:0
        windowNumber:windowNumber context:nil eventNumber:4 clickCount:1 pressure:1]];
}

- (BOOL)verifyWindowEventIsolationFrom:(NSInteger)oldWindow {
    [self rightClickInListFromWindow:oldWindow];
    VERIFY(_popup.hidden && !_menuAccessibility.root);
    [self rightClickInListFromWindow:self.window.windowNumber];
    VERIFY(!_popup.hidden && _menuAccessibility.root);
    [self dismissForInactiveWindow];
    return YES;
}

- (BOOL)verifyAccessibility {
    VERIFY([self focusEditor]);
    [self rightClickInListFromWindow:self.window.windowNumber];
    NSAccessibilityElement *menu = _menuAccessibility.root;
    NSAccessibilityElement *paste = [_menuAccessibility elementFor:_scene.paste];
    NSAccessibilityElement *disabled = [_menuAccessibility elementFor:_scene.disabled];
    VERIFY(menu.isAccessibilityElement && [menu.accessibilityRole isEqualToString:NSAccessibilityMenuRole]);
    VERIFY([self.accessibilityChildren isEqualToArray:@[menu]] && menu.accessibilityParent == self);
    VERIFY(paste.accessibilityParent == menu && [paste.accessibilityLabel isEqualToString:@"Paste options"]);
    VERIFY([paste.accessibilityRole isEqualToString:NSAccessibilityMenuItemRole] && !paste.isAccessibilityExpanded);
    VERIFY(disabled.isAccessibilityElement && !disabled.isAccessibilityEnabled && ![disabled accessibilityPerformPress]);
    VERIFY([paste accessibilityPerformShowMenu] && paste.isAccessibilityExpanded);
    NSAccessibilityElement *submenu = [_menuAccessibility elementFor:_scene.submenu];
    NSAccessibilityElement *merge = [_menuAccessibility elementFor:_scene.merge];
    NSAccessibilityElement *overwrite = [_menuAccessibility elementFor:_scene.overwrite];
    VERIFY([paste.accessibilityChildren isEqualToArray:@[submenu]] && submenu.accessibilityParent == paste);
    VERIFY(merge.isAccessibilityFocused && [self accessibilityFocusedUIElement] == merge);
    const UiRect clip = element(&_scene, _scene.overwrite).clip;
    const NSRect rect = [self.window convertRectToScreen:[self convertRect:NSMakeRect(clip.x, clip.y, clip.width, clip.height) toView:nil]];
    VERIFY(NSEqualRects(overwrite.accessibilityFrame, rect));
    VERIFY([self accessibilityHitTest:NSMakePoint(NSMidX(rect), NSMidY(rect))] == overwrite);

    ui_key(_scene.ui, UI_ESCAPE);
    [self refreshFrom:2];
    VERIFY(!paste.isAccessibilityExpanded && !overwrite.isAccessibilityElement && ![overwrite accessibilityPerformPress]);
    VERIFY([paste accessibilityPerformPress]);
    VERIFY(![overwrite accessibilityPerformPress]); // A reopened item gets a new AX object.
    NSAccessibilityElement *current = [_menuAccessibility elementFor:_scene.overwrite];
    VERIFY(current != overwrite && [current accessibilityPerformPress]);
    VERIFY(strcmp(element(&_scene, _scene.status).text, "Overwrite selected") == 0);
    VERIFY(!menu.isAccessibilityElement && ![paste accessibilityPerformPress] && [self editorFocused]);
    return YES;
}

- (BOOL)verifyWithMenu:(NSMenu *)nativeMenu {
    [self layoutSubtreeIfNeeded];
    const NSPoint overlap = NSMakePoint(550, 216);
    NSView *target = [self hitAt:overlap];
    if (target != _field && ![target isDescendantOf:_field]) {
        fputs("Initial AppKit hit did not reach the native text field.\n", stderr);
        return NO;
    }

    const UiRect action = element(&_scene, _scene.actions).bounds;
    const float x = action.x + action.width / 2, y = action.y + action.height / 2;
    ui_pointer(_scene.ui, UI_PRESS, x, y);
    ui_pointer(_scene.ui, UI_RELEASE, x, y);
    ui_key(_scene.ui, UI_DOWN);
    ui_key(_scene.ui, UI_RIGHT);
    [self refreshFrom:0];
    if (![self verifyOverlayAt:overlap]) return NO;

    const NSRect wideField = _field.frame;
    [self.window setContentSize:NSMakeSize(640, 460)];
    [self layoutSubtreeIfNeeded];
    const UiRect field = element(&_scene, _scene.field).bounds;
    const NSRect narrowField = NSMakeRect(field.x, field.y, field.width, field.height);
    if (NSEqualRects(wideField, narrowField) || !NSEqualRects(_field.frame, narrowField)
        || ui_popup_count(_scene.ui) != 2 || ui_focus(_scene.ui) != _scene.merge) {
        fputs("Resizing did not reflow the native field while preserving popup state.\n", stderr);
        return NO;
    }
    const UiRect submenu = element(&_scene, _scene.overwrite).clip;
    const NSRect intersection = NSIntersectionRect(narrowField,
        NSMakeRect(submenu.x, submenu.y, submenu.width, submenu.height));
    if (NSIsEmptyRect(intersection)) {
        fputs("The resized submenu did not overlap the native text field.\n", stderr);
        return NO;
    }
    const NSPoint moved = NSMakePoint(NSMidX(intersection), NSMidY(intersection));
    if (![self verifyOverlayAt:moved]) return NO;

    ui_close_menus(_scene.ui);
    [self refreshFrom:2];
    target = [self hitAt:moved];
    VERIFY(target == _field || [target isDescendantOf:_field]);

    VERIFY([self.window makeFirstResponder:_field] && _field.currentEditor != nil);
    const UiRect view = element(&_scene, _scene.view).bounds;
    const UiRect actions = element(&_scene, _scene.actions).bounds;
    [self clickAt:NSMakePoint(view.x + 12, view.y + 12)];
    VERIFY(element(&_scene, _scene.view_menu).layer == 1);
    const UiRect viewPanel = element(&_scene, _scene.view_menu).clip;
    const NSPoint oldMenuPixel = NSMakePoint(viewPanel.x + 12, viewPanel.y + 12);
    VERIFY([self verifyOverlayPixelAt:oldMenuPixel alpha:255]);
    [self clickAt:NSMakePoint(actions.x + 12, actions.y + 12)];
    VERIFY(ui_popup_count(_scene.ui) == 1 && !element(&_scene, _scene.view_menu).id);
    VERIFY(element(&_scene, _scene.menu).layer == 1 && self.window.firstResponder == self);
    VERIFY([self verifyOverlayPixelAt:oldMenuPixel alpha:0]);
    ui_key(_scene.ui, UI_DOWN);
    ui_key(_scene.ui, UI_RIGHT);
    [self refreshFrom:1];
    VERIFY(ui_popup_count(_scene.ui) == 2);
    // Exercise the same delegate entry that AppKit calls when native menu tracking begins.
    [nativeMenu.delegate menuWillOpen:nativeMenu];
    VERIFY(ui_popup_count(_scene.ui) == 0 && _popup.hidden);
    VERIFY(_field.currentEditor != nil && self.window.firstResponder == _field.currentEditor);
    target = [self hitAt:moved];
    VERIFY(target == _field || [target isDescendantOf:_field]);

    [self showLastTrack:nil];
    const UiRect last = element(&_scene, _scene.tracks[SCENE_TRACKS - 1]).clip;
    const NSPoint edge = NSMakePoint(last.x + last.width - 1, last.y + last.height - 1);
    [[self hitAt:edge] rightMouseDown:[NSEvent mouseEventWithType:NSEventTypeRightMouseDown
        location:[self convertPoint:edge toView:nil] modifierFlags:0 timestamp:0
        windowNumber:self.window.windowNumber context:nil eventNumber:3 clickCount:1 pressure:1]];
    VERIFY(element(&_scene, _scene.menu).layer == 1);
    VERIFY(ui_key(_scene.ui, UI_ESCAPE) == UI_NONE);
    [self refreshFrom:1];
    VERIFY(ui_focus(_scene.ui) == _scene.tracks[SCENE_TRACKS - 1]);
    NSString *f10 = [NSString stringWithFormat:@"%C", (unichar)NSF10FunctionKey];
    [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint
        modifierFlags:NSEventModifierFlagShift timestamp:0 windowNumber:self.window.windowNumber context:nil
        characters:f10 charactersIgnoringModifiers:f10 isARepeat:NO keyCode:109]];
    VERIFY(ui_popup_count(_scene.ui) == 1 && element(&_scene, _scene.menu).layer == 1);
    [self dismissForInactiveWindow];
    VERIFY(_popup.hidden);
    return YES;
}
@end

static NSMenu *install_menus(DemoView *view)
{
    NSMenu *main = [NSMenu new];
    NSMenuItem *appHeading = [NSMenuItem new];
    [main addItem:appHeading];
    NSMenu *app = [[NSMenu alloc] initWithTitle:@"Retained UI Prototype"];
    appHeading.submenu = app;
    app.delegate = view;
    [app addItemWithTitle:@"Quit Retained UI Prototype" action:@selector(terminate:) keyEquivalent:@"q"];

    NSMenuItem *viewHeading = [[NSMenuItem alloc] initWithTitle:@"View" action:nil keyEquivalent:@""];
    [main addItem:viewHeading];
    NSMenu *nativeView = [[NSMenu alloc] initWithTitle:@"View"];
    viewHeading.submenu = nativeView;
    nativeView.delegate = view;
    [nativeView addItemWithTitle:@"Scroll to first track" action:@selector(showFirstTrack:) keyEquivalent:@""].target = view;
    [nativeView addItemWithTitle:@"Scroll to last track" action:@selector(showLastTrack:) keyEquivalent:@""].target = view;
    NSApp.mainMenu = main;
    return nativeView;
}

@interface DemoWorkspace : NSObject
- (instancetype)initForSmokeTest:(BOOL)smoke;
- (void)panelCloseRequested:(uint64_t)request;
- (BOOL)verify;
- (BOOL)verifySortTree;
- (BOOL)useProjectTreeInJapanese:(BOOL)japanese;
- (void)run;
- (void)floatTree:(id)sender;
- (void)dockTree:(id)sender;
#ifdef RETAINED_UI_EXTERNAL_LIBRARIES
- (BOOL)verifyExternalCheckbox;
- (BOOL)verifyExternalRadio;
- (BOOL)verifySettingsWrittenTo:(NSString *)path;
- (BOOL)verifySettingsRestoredFrom:(NSString *)path;
#endif
@end

static void panel_event(wh_window *window, const wh_event *event, void *userdata)
{
    (void)window;
    if (event->kind == WH_CLOSE_REQUESTED)
        [(__bridge DemoWorkspace *)userdata panelCloseRequested:event->state.pending_close];
}

@implementation DemoWorkspace {
    wh_context *_host;
    wh_window *_main, *_panel;
    DemoView *_tree;
    NSView *_dockButton;
    NSMenu *_nativeMenu;
    BOOL _smoke, _restoreEditor;
#ifdef RETAINED_UI_EXTERNAL_LIBRARIES
    wh_window *_settings;
    PrototypeClassicControl *_workspaceCheckbox;
    BOOL _workspaceToolbarEnabled;
    NSUInteger _workspaceToolbarChanges;
    wh_window *_metronome;
    PrototypeClassicControl *_metronomeRadios;
    NSButton *_metronomeOK;
    NSInteger _metronomeTiming;
    NSUInteger _metronomeChanges;
    NSURL *_testSettingsURL;
#endif
}

- (instancetype)initForSmokeTest:(BOOL)smoke {
    self = [super init];
    if (!self) return nil;
    _smoke = smoke;
    const wh_window_options options = {"Retained UI Prototype", 820, 540, NULL, NULL, NULL};
    if (wh_context_create(&_host) != WH_OK || wh_window_create(_host, &options, &_main) != WH_OK) return nil;
    NSWindow *main = wh_macos_window(_main);
    main.contentMinSize = NSMakeSize(620, 420);
    main.alphaValue = smoke ? 0 : 1;
    [main center];
    NSView *content = wh_macos_content_view(_main);
    _tree = [[DemoView alloc] initWithFrame:content.bounds];
    if (!_tree) return nil;
    _tree.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
#ifdef RETAINED_UI_EXTERNAL_LIBRARIES
    __weak DemoWorkspace *workspace = self;
    _dockButton = [[PrototypeClassicControl alloc] initButtonWithFrame:NSMakeRect(24, 24, 108, 30)
        activate:^{ [workspace dockTree:nil]; }];
    if (!_dockButton) return nil;
#else
    NSButton *dockButton = [NSButton buttonWithTitle:@"Dock Tree" target:self action:@selector(dockTree:)];
    NSSize buttonSize = dockButton.intrinsicContentSize;
    dockButton.frame = NSMakeRect(24, 24, buttonSize.width + 20, buttonSize.height + 8);
    _dockButton = dockButton;
#endif
    _dockButton.hidden = YES;
    [content addSubview:_dockButton];
    [content addSubview:_tree];
    _nativeMenu = install_menus(_tree);
    [_nativeMenu addItem:NSMenuItem.separatorItem];
    [_nativeMenu addItemWithTitle:@"Float Tree" action:@selector(floatTree:) keyEquivalent:@""].target = self;
    [_nativeMenu addItemWithTitle:@"Dock Tree" action:@selector(dockTree:) keyEquivalent:@""].target = self;
#ifdef RETAINED_UI_EXTERNAL_LIBRARIES
    [_nativeMenu addItemWithTitle:@"Test Settings…" action:@selector(showSettings:) keyEquivalent:@""].target = self;
    [_nativeMenu addItemWithTitle:@"Test Metronome…" action:@selector(showMetronome:) keyEquivalent:@""].target = self;
#endif
    return self;
}

- (void)dealloc {
#ifdef RETAINED_UI_EXTERNAL_LIBRARIES
    if (_settings) wh_window_destroy(_settings);
    if (_metronome) wh_window_destroy(_metronome);
#endif
    if (_panel) wh_window_destroy(_panel);
    if (_main) wh_window_destroy(_main);
    if (_host) wh_context_destroy(_host);
}

- (BOOL)createPanel {
    if (_panel) return YES;
    const wh_window_options options = {"Floating Tree", 700, 460, _main, panel_event, (__bridge void *)self};
    if (wh_window_create(_host, &options, &_panel) != WH_OK) return NO;
    NSWindow *panel = wh_macos_window(_panel);
    panel.contentMinSize = NSMakeSize(620, 420);
    panel.alphaValue = _smoke ? 0 : 1;
    const NSRect frame = wh_macos_window(_main).frame;
    [panel setFrameTopLeftPoint:NSMakePoint(NSMinX(frame) + 160, NSMaxY(frame) - 76)];
    return YES;
}

- (void)attachTreeTo:(wh_window *)destination restoreEditor:(BOOL)restore {
    NSView *content = wh_macos_content_view(destination);
    if (!content) return;
    if (_tree.superview != content) {
        [_tree dismissForInactiveWindow];
        [_tree removeFromSuperview];
        _tree.frame = content.bounds;
        [content addSubview:_tree];
        [_tree layoutSubtreeIfNeeded];
    }
    _dockButton.hidden = destination == _main;
    if (!_smoke) wh_window_request_focus(destination);
    if (restore) [_tree focusEditor];
    else [content.window makeFirstResponder:_tree];
}

- (void)floatTree:(id)sender {
    if (![self createPanel] || _tree.window == wh_macos_window(_panel)) return;
    const BOOL restore = [_tree willRestoreEditor];
    if (wh_window_set_shown(_panel, true) == WH_OK) [self attachTreeTo:_panel restoreEditor:restore];
}

- (void)dockTree:(id)sender {
    if (!_panel || _tree.window != wh_macos_window(_panel)) return;
    wh_state state;
    if (wh_window_get_state(_panel, &state) != WH_OK || state.pending_close) return;
    [self attachTreeTo:_main restoreEditor:[_tree willRestoreEditor]];
    wh_window_set_shown(_panel, false);
}

- (void)panelCloseRequested:(uint64_t)request {
    _restoreEditor = [_tree willRestoreEditor];
    [_tree dismissForInactiveWindow];
    if (_smoke) return;
    dispatch_async(dispatch_get_main_queue(), ^{
        NSWindow *panel = wh_macos_window(self->_panel);
        wh_state state;
        if (!panel || wh_window_get_state(self->_panel, &state) != WH_OK || state.pending_close != request) return;
        NSAlert *alert = [NSAlert new];
        alert.messageText = @"Dock the floating Tree?";
        [alert addButtonWithTitle:@"Keep Open"];
        [alert addButtonWithTitle:@"Dock Tree"];
        [alert beginSheetModalForWindow:panel completionHandler:^(NSModalResponse answer) {
            [self resolvePanelClose:request keepOpen:answer != NSAlertSecondButtonReturn];
        }];
    });
}

- (void)resolvePanelClose:(uint64_t)request keepOpen:(BOOL)keepOpen {
    if (wh_window_resolve_close(_panel, request, keepOpen ? WH_CLOSE_CANCEL : WH_CLOSE_ACCEPT) != WH_OK) return;
    if (keepOpen) {
        [self attachTreeTo:_panel restoreEditor:_restoreEditor];
    } else {
        [self attachTreeTo:_main restoreEditor:_restoreEditor];
        wh_window_destroy(_panel);
        _panel = NULL;
    }
}

- (BOOL)verify {
    VERIFY([_tree verifyWithMenu:_nativeMenu]);
    VERIFY([_tree verifyAccessibility]);
    VERIFY([_tree verifyPresentationRecovery]);
    VERIFY(wh_window_set_shown(_main, true) == WH_OK);
    VERIFY([_tree focusEditor] && [_tree openTestSubmenu]);
    NSAccessibilityElement *oldMenu = _tree.accessibilityChildren.firstObject;
    [self floatTree:nil];
    NSWindow *panel = wh_macos_window(_panel);
    VERIFY(panel.parentWindow == wh_macos_window(_main) && _tree.window == panel);
    VERIFY([_tree menuSurfaceHidden] && [_tree editorFocused]);
    VERIFY(oldMenu && !oldMenu.isAccessibilityElement && oldMenu.accessibilityParent == nil);
    wh_metrics metrics;
    VERIFY(wh_window_get_metrics(_panel, &metrics) == WH_OK);
    VERIFY(metrics.width == NSWidth(_tree.bounds) && metrics.height == NSHeight(_tree.bounds)
           && metrics.scale == panel.backingScaleFactor);
    VERIFY([_tree verifyWindowEventIsolationFrom:wh_macos_window(_main).windowNumber]);
    VERIFY([_tree verifyAccessibility]);

    VERIFY([_tree openTestSubmenu]);
    [[NSNotificationCenter defaultCenter] postNotificationName:NSWindowDidResignKeyNotification object:panel];
    VERIFY([_tree menuSurfaceHidden] && [_tree fieldCanReceivePointer]);
    VERIFY([_tree focusEditor] && [_tree openTestSubmenu]);
    [_nativeMenu.delegate menuWillOpen:_nativeMenu];
    VERIFY([_tree menuSurfaceHidden] && [_tree editorFocused] && [_tree fieldCanReceivePointer]);

    VERIFY([_tree openTestSubmenu]);
    [panel performClose:nil];
    wh_state state;
    VERIFY(wh_window_get_state(_panel, &state) == WH_OK && state.pending_close && [_tree menuSurfaceHidden]);
    [self resolvePanelClose:state.pending_close keepOpen:YES];
    VERIFY(wh_window_get_state(_panel, &state) == WH_OK && !state.pending_close && panel.visible);
    VERIFY(_tree.window == panel && [_tree editorFocused]);
    [panel performClose:nil];
    VERIFY(wh_window_get_state(_panel, &state) == WH_OK && state.pending_close);
    [self resolvePanelClose:state.pending_close keepOpen:NO];
    VERIFY(!_panel && _tree.window == wh_macos_window(_main) && [_tree editorFocused]);
    VERIFY([_tree openTestSubmenu]);
#ifdef RETAINED_UI_EXTERNAL_LIBRARIES
    VERIFY([self verifyExternalDockButton]);
#endif
    return YES;
}

- (BOOL)useProjectTreeInJapanese:(BOOL)japanese { return [_tree useProjectTreeInJapanese:japanese]; }

- (BOOL)verifySortTree {
    VERIFY(wh_window_set_shown(_main, true) == WH_OK);
    VERIFY([_tree verifySortTreeInJapanese:NO]);
    [self floatTree:nil];
    VERIFY(_tree.window == wh_macos_window(_panel));
    [wh_macos_window(_panel) setContentSize:NSMakeSize(640, 460)];
    [_tree layoutSubtreeIfNeeded];
    VERIFY([_tree verifySortTreeInJapanese:YES]);
    return YES;
}

#ifdef RETAINED_UI_EXTERNAL_LIBRARIES
- (BOOL)commitWorkspaceToolbar:(BOOL)toolbar metronome:(NSInteger)timing {
    if (_testSettingsURL) {
        NSDictionary *settings = @{@"workspaceToolbar": @(toolbar), @"metronomeTiming": @(timing)};
        NSError *error = nil;
        NSData *data = [NSPropertyListSerialization dataWithPropertyList:settings
            format:NSPropertyListBinaryFormat_v1_0 options:0 error:&error];
        if (!data || ![data writeToURL:_testSettingsURL options:NSDataWritingAtomic error:&error]) {
            fprintf(stderr, "Could not save prototype settings: %s\n", error.localizedDescription.UTF8String);
            return NO;
        }
    }
    _workspaceToolbarEnabled = toolbar;
    _metronomeTiming = timing;
    return YES;
}

- (void)setWorkspaceToolbarEnabled:(BOOL)enabled {
    _workspaceToolbarEnabled = enabled;
    [_workspaceCheckbox setChecked:enabled];
}

- (BOOL)openSettings {
    wh_state state;
    if (_settings && wh_window_get_state(_settings, &state) == WH_OK && state.closed) {
        wh_window_destroy(_settings);
        _settings = NULL;
        _workspaceCheckbox = nil;
    }
    if (!_settings) {
        const wh_window_options options = {"Test Settings", 310, 90, _main, NULL, NULL};
        if (wh_window_create(_host, &options, &_settings) != WH_OK) return NO;
        NSWindow *settings = wh_macos_window(_settings);
        settings.alphaValue = _smoke ? 0 : 1;
        __weak DemoWorkspace *workspace = self;
        _workspaceCheckbox = [[PrototypeClassicControl alloc]
            initCheckboxWithFrame:NSMakeRect(20, 32, 270, 24) checked:_workspaceToolbarEnabled
            changed:^(BOOL checked) {
                DemoWorkspace *owner = workspace;
                if (!owner) return;
                if (![owner commitWorkspaceToolbar:checked metronome:owner->_metronomeTiming]) {
                    [owner->_workspaceCheckbox setChecked:owner->_workspaceToolbarEnabled];
                    return;
                }
                ++owner->_workspaceToolbarChanges;
            }];
        if (!_workspaceCheckbox) {
            wh_window_destroy(_settings);
            _settings = NULL;
            return NO;
        }
        [wh_macos_content_view(_settings) addSubview:_workspaceCheckbox];
        settings.initialFirstResponder = _workspaceCheckbox;
    }
    if (wh_window_set_shown(_settings, true) != WH_OK) return NO;
    if (!_smoke) wh_window_request_focus(_settings);
    return YES;
}

- (void)showSettings:(id)sender { [self openSettings]; }

- (NSEvent *)checkboxPointer:(NSEventType)kind x:(CGFloat)x {
    const NSPoint point = [_workspaceCheckbox convertPoint:NSMakePoint(x, 12) toView:nil];
    return [NSEvent mouseEventWithType:kind location:point modifierFlags:0 timestamp:0
        windowNumber:_workspaceCheckbox.window.windowNumber context:nil eventNumber:1 clickCount:1
        pressure:kind == NSEventTypeLeftMouseUp ? 0 : 1];
}

- (NSEvent *)checkboxKey:(NSEventType)kind code:(unsigned short)code characters:(NSString *)characters {
    return [NSEvent keyEventWithType:kind location:NSZeroPoint modifierFlags:0 timestamp:0
        windowNumber:_workspaceCheckbox.window.windowNumber context:nil characters:characters
        charactersIgnoringModifiers:characters isARepeat:NO keyCode:code];
}

- (BOOL)checkboxMatches:(BOOL)value changes:(NSUInteger)changes {
    return _workspaceToolbarEnabled == value && _workspaceToolbarChanges == changes
        && [_workspaceCheckbox.accessibilityValue isEqual:@(value ? 1 : 0)];
}

- (BOOL)verifyExternalCheckbox {
    VERIFY(wh_window_set_shown(_main, true) == WH_OK && [self openSettings]);
    NSWindow *settings = wh_macos_window(_settings);
    VERIFY(_workspaceCheckbox.window == settings && settings.parentWindow == wh_macos_window(_main));
    VERIFY(_workspaceCheckbox.isAccessibilityElement
        && [_workspaceCheckbox.accessibilityRole isEqualToString:NSAccessibilityCheckBoxRole]);
    VERIFY([_workspaceCheckbox verifyClassicAppearance]);

    [self setWorkspaceToolbarEnabled:YES];
    [self setWorkspaceToolbarEnabled:YES];
    VERIFY([self checkboxMatches:YES changes:0]);
    [_workspaceCheckbox mouseDown:[self checkboxPointer:NSEventTypeLeftMouseDown x:10]];
    VERIFY([self checkboxMatches:YES changes:0]);
    [_workspaceCheckbox mouseUp:[self checkboxPointer:NSEventTypeLeftMouseUp x:10]];
    VERIFY([self checkboxMatches:NO changes:1]);

    VERIFY([settings makeFirstResponder:_workspaceCheckbox]);
    [_workspaceCheckbox keyDown:[self checkboxKey:NSEventTypeKeyDown code:49 characters:@" "]];
    VERIFY([self checkboxMatches:NO changes:1]);
    [_workspaceCheckbox keyUp:[self checkboxKey:NSEventTypeKeyUp code:49 characters:@" "]];
    VERIFY([self checkboxMatches:YES changes:2]);
    VERIFY([_workspaceCheckbox accessibilityPerformPress] && [self checkboxMatches:NO changes:3]);

    const CGFloat outside = NSWidth(_workspaceCheckbox.bounds) + 4;
    [_workspaceCheckbox mouseDown:[self checkboxPointer:NSEventTypeLeftMouseDown x:10]];
    [_workspaceCheckbox mouseDragged:[self checkboxPointer:NSEventTypeLeftMouseDragged x:outside]];
    [_workspaceCheckbox mouseUp:[self checkboxPointer:NSEventTypeLeftMouseUp x:outside]];
    VERIFY([self checkboxMatches:NO changes:3]);
    [_workspaceCheckbox keyDown:[self checkboxKey:NSEventTypeKeyDown code:49 characters:@" "]];
    [_workspaceCheckbox keyDown:[self checkboxKey:NSEventTypeKeyDown code:53 characters:@"\033"]];
    [_workspaceCheckbox keyUp:[self checkboxKey:NSEventTypeKeyUp code:49 characters:@" "]];
    VERIFY([self checkboxMatches:NO changes:3]);

    [_workspaceCheckbox setControlEnabled:NO];
    VERIFY(!_workspaceCheckbox.isAccessibilityEnabled && ![_workspaceCheckbox accessibilityPerformPress]);
    [_workspaceCheckbox mouseDown:[self checkboxPointer:NSEventTypeLeftMouseDown x:10]];
    [_workspaceCheckbox mouseUp:[self checkboxPointer:NSEventTypeLeftMouseUp x:10]];
    VERIFY([self checkboxMatches:NO changes:3]);
    [self setWorkspaceToolbarEnabled:YES];
    VERIFY([self checkboxMatches:YES changes:3]);

    NSBitmapImageRep *bitmap = [_workspaceCheckbox bitmapImageRepForCachingDisplayInRect:_workspaceCheckbox.bounds];
    VERIFY(bitmap);
    [_workspaceCheckbox cacheDisplayInRect:_workspaceCheckbox.bounds toBitmapImageRep:bitmap];
    const NSInteger indicatorX = (NSInteger)(bitmap.pixelsWide * 10 / NSWidth(_workspaceCheckbox.bounds));
    VERIFY([bitmap colorAtX:indicatorX y:bitmap.pixelsHigh / 2].alphaComponent > 0.9);
    [settings performClose:nil];
    wh_state state;
    VERIFY(wh_window_get_state(_settings, &state) == WH_OK && state.closed);
    VERIFY([self openSettings] && [self checkboxMatches:YES changes:3]);
    return YES;
}

- (BOOL)openMetronome {
    wh_state state;
    if (_metronome && wh_window_get_state(_metronome, &state) == WH_OK && state.closed) {
        wh_window_destroy(_metronome);
        _metronome = NULL;
        _metronomeRadios = nil;
        _metronomeOK = nil;
    }
    if (!_metronome) {
        const wh_window_options options = {"Test Metronome", 300, 114, _main, NULL, NULL};
        if (wh_window_create(_host, &options, &_metronome) != WH_OK) return NO;
        NSWindow *window = wh_macos_window(_metronome);
        window.alphaValue = _smoke ? 0 : 1;
        __weak DemoWorkspace *workspace = self;
        _metronomeRadios = [[PrototypeClassicControl alloc]
            initMetronomeWithFrame:NSMakeRect(20, 54, 260, 40) selected:_metronomeTiming changed:^(NSInteger selected) {
                DemoWorkspace *owner = workspace;
                if (owner) ++owner->_metronomeChanges;
            } cancel:^{ [workspace cancelMetronome:nil]; }];
        if (!_metronomeRadios) {
            wh_window_destroy(_metronome);
            _metronome = NULL;
            return NO;
        }
        NSView *content = wh_macos_content_view(_metronome);
        [content addSubview:_metronomeRadios];
        window.initialFirstResponder = _metronomeRadios;
        _metronomeOK = [NSButton buttonWithTitle:@"OK" target:self action:@selector(acceptMetronome:)];
        _metronomeOK.frame = NSMakeRect(200, 12, 80, 28);
        _metronomeOK.keyEquivalent = @"\r";
        NSButton *cancel = [NSButton buttonWithTitle:@"Cancel" target:self action:@selector(cancelMetronome:)];
        cancel.frame = NSMakeRect(112, 12, 80, 28);
        [content addSubview:_metronomeOK];
        [content addSubview:cancel];
    }
    if (wh_window_set_shown(_metronome, true) != WH_OK) return NO;
    if (!_smoke) wh_window_request_focus(_metronome);
    return YES;
}

- (void)showMetronome:(id)sender { [self openMetronome]; }

- (void)acceptMetronome:(id)sender {
    const NSInteger selected = _metronomeRadios.selectedRadioIndex;
    if (selected >= 0 && ![self commitWorkspaceToolbar:_workspaceToolbarEnabled metronome:selected]) return;
    [wh_macos_window(_metronome) performClose:nil];
}

- (void)cancelMetronome:(id)sender { [wh_macos_window(_metronome) performClose:nil]; }

- (void)clickRadioAtIndex:(NSInteger)index {
    const NSPoint point = [_metronomeRadios convertPoint:NSMakePoint(10, index * 20 + 8) toView:nil];
    const NSInteger window = _metronomeRadios.window.windowNumber;
    [_metronomeRadios mouseDown:[NSEvent mouseEventWithType:NSEventTypeLeftMouseDown location:point
        modifierFlags:0 timestamp:0 windowNumber:window context:nil eventNumber:10 clickCount:1 pressure:1]];
    [_metronomeRadios mouseUp:[NSEvent mouseEventWithType:NSEventTypeLeftMouseUp location:point
        modifierFlags:0 timestamp:0 windowNumber:window context:nil eventNumber:11 clickCount:1 pressure:0]];
}

- (void)metronomeKey:(unsigned short)key characters:(NSString *)characters {
    [_metronomeRadios keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0
        timestamp:0 windowNumber:_metronomeRadios.window.windowNumber context:nil characters:characters
        charactersIgnoringModifiers:characters isARepeat:NO keyCode:key]];
}

- (BOOL)verifyExternalRadio {
    VERIFY(wh_window_set_shown(_main, true) == WH_OK && [self openMetronome]);
    NSWindow *window = wh_macos_window(_metronome);
    VERIFY(_metronomeRadios.window == window && window.parentWindow == wh_macos_window(_main));
    VERIFY([_metronomeRadios verifyClassicAppearance]);
    NSArray<NSAccessibilityElement *> *options = _metronomeRadios.accessibilityChildren;
    VERIFY(options.count == 2 && [_metronomeRadios.accessibilityRole isEqualToString:NSAccessibilityRadioGroupRole]);
    VERIFY([options[0].accessibilityRole isEqualToString:NSAccessibilityRadioButtonRole]
        && [options[0].accessibilityLabel isEqualToString:@"Record Only"]
        && [options[1].accessibilityLabel isEqualToString:@"All Playback"]);
    VERIFY([_metronomeRadios.accessibilitySelectedChildren isEqualToArray:@[options[0]]]);

    [_metronomeRadios setSelectedRadioIndex:1];
    VERIFY(_metronomeRadios.selectedRadioIndex == 1 && _metronomeChanges == 0 && _metronomeTiming == 0);
    [_metronomeRadios setSelectedRadioIndex:0];
    VERIFY(_metronomeRadios.selectedRadioIndex == 0 && _metronomeChanges == 0);
    [self clickRadioAtIndex:1];
    VERIFY(_metronomeRadios.selectedRadioIndex == 1 && _metronomeChanges == 1
        && [options[0].accessibilityValue isEqual:@0] && [options[1].accessibilityValue isEqual:@1]);
    [self clickRadioAtIndex:1];
    VERIFY(_metronomeChanges == 1);

    NSString *right = [NSString stringWithFormat:@"%C", (unichar)NSRightArrowFunctionKey];
    NSString *left = [NSString stringWithFormat:@"%C", (unichar)NSLeftArrowFunctionKey];
    [self metronomeKey:124 characters:right];
    VERIFY(_metronomeRadios.selectedRadioIndex == 0 && _metronomeChanges == 2
        && _metronomeRadios.accessibilityFocusedUIElement == options[0]);
    [_metronomeRadios setRadioOptionAtIndex:1 enabled:NO];
    [self metronomeKey:123 characters:left];
    VERIFY(_metronomeRadios.selectedRadioIndex == 0 && _metronomeChanges == 2
        && !options[1].isAccessibilityEnabled && ![options[1] accessibilityPerformPress]);
    [_metronomeRadios setRadioOptionAtIndex:1 enabled:YES];
    VERIFY([options[1] accessibilityPerformPress] && _metronomeRadios.selectedRadioIndex == 1
        && _metronomeChanges == 3 && _metronomeTiming == 0);
    VERIFY([options[1] accessibilityPerformPress] && _metronomeChanges == 3);
    VERIFY([_metronomeRadios.accessibilitySelectedChildren isEqualToArray:@[options[1]]]);

    NSBitmapImageRep *bitmap = [_metronomeRadios bitmapImageRepForCachingDisplayInRect:_metronomeRadios.bounds];
    VERIFY(bitmap);
    [_metronomeRadios cacheDisplayInRect:_metronomeRadios.bounds toBitmapImageRep:bitmap];
    const NSInteger indicatorX = (NSInteger)(bitmap.pixelsWide * 7 / NSWidth(_metronomeRadios.bounds));
    const NSInteger indicatorY = (NSInteger)(bitmap.pixelsHigh * 8 / NSHeight(_metronomeRadios.bounds));
    VERIFY([bitmap colorAtX:indicatorX y:indicatorY].alphaComponent > 0.9);

    [self metronomeKey:53 characters:@"\033"];
    wh_state state;
    VERIFY(wh_window_get_state(_metronome, &state) == WH_OK && state.closed && _metronomeTiming == 0);
    VERIFY([self openMetronome] && _metronomeRadios.selectedRadioIndex == 0 && _metronomeChanges == 3);
    [self clickRadioAtIndex:1];
    [_metronomeOK performClick:nil];
    VERIFY(wh_window_get_state(_metronome, &state) == WH_OK && state.closed && _metronomeTiming == 1);
    VERIFY([self openMetronome] && _metronomeRadios.selectedRadioIndex == 1 && _metronomeChanges == 4);
    return YES;
}

- (BOOL)verifySettingsWrittenTo:(NSString *)path {
    VERIFY(path.isAbsolutePath && ![[NSFileManager defaultManager] fileExistsAtPath:path]);
    _testSettingsURL = [NSURL fileURLWithPath:path];
    VERIFY(wh_window_set_shown(_main, true) == WH_OK && [self openSettings] && [self openMetronome]);

    [_workspaceCheckbox mouseDown:[self checkboxPointer:NSEventTypeLeftMouseDown x:10]];
    [_workspaceCheckbox mouseUp:[self checkboxPointer:NSEventTypeLeftMouseUp x:10]];
    VERIFY([self checkboxMatches:YES changes:1]);
    [self clickRadioAtIndex:1];
    VERIFY(_metronomeRadios.selectedRadioIndex == 1 && _metronomeTiming == 0 && _metronomeChanges == 1);
    [_metronomeOK performClick:nil];
    VERIFY(_metronomeTiming == 1 && [self openMetronome] && _metronomeRadios.selectedRadioIndex == 1);

    NSData *committed = [NSData dataWithContentsOfURL:_testSettingsURL];
    VERIFY(committed.length > 0);
    [self clickRadioAtIndex:0];
    VERIFY(_metronomeRadios.selectedRadioIndex == 0 && _metronomeChanges == 2);
    [self metronomeKey:53 characters:@"\033"];
    wh_state state;
    VERIFY(wh_window_get_state(_metronome, &state) == WH_OK && state.closed && _metronomeTiming == 1);
    VERIFY([committed isEqualToData:[NSData dataWithContentsOfURL:_testSettingsURL]]);
    return YES;
}

- (BOOL)verifySettingsRestoredFrom:(NSString *)path {
    VERIFY(path.isAbsolutePath);
    _testSettingsURL = [NSURL fileURLWithPath:path];
    NSData *committed = [NSData dataWithContentsOfURL:_testSettingsURL];
    VERIFY(committed.length > 0);
    id value = [NSPropertyListSerialization propertyListWithData:committed
        options:NSPropertyListImmutable format:NULL error:NULL];
    VERIFY([value isKindOfClass:NSDictionary.class]);
    NSDictionary *settings = value;
    NSNumber *toolbar = settings[@"workspaceToolbar"];
    NSNumber *timing = settings[@"metronomeTiming"];
    VERIFY([toolbar isKindOfClass:NSNumber.class] && [timing isKindOfClass:NSNumber.class]);
    VERIFY(([toolbar isEqual:@0] || [toolbar isEqual:@1]) && ([timing isEqual:@0] || [timing isEqual:@1]));
    _workspaceToolbarEnabled = toolbar.boolValue;
    _metronomeTiming = timing.integerValue;
    VERIFY(wh_window_set_shown(_main, true) == WH_OK && [self openSettings] && [self openMetronome]);
    VERIFY([self checkboxMatches:YES changes:0]);
    VERIFY(_metronomeTiming == 1 && _metronomeRadios.selectedRadioIndex == 1 && _metronomeChanges == 0);
    VERIFY([committed isEqualToData:[NSData dataWithContentsOfURL:_testSettingsURL]]);
    return YES;
}

- (BOOL)verifyExternalDockButton {
    [self floatTree:nil];
    VERIFY(_tree.window == wh_macos_window(_panel) && !_dockButton.hidden);
    VERIFY([(PrototypeClassicControl *)_dockButton verifyClassicAppearance]);
    NSBitmapImageRep *bitmap = [_dockButton bitmapImageRepForCachingDisplayInRect:_dockButton.bounds];
    VERIFY(bitmap);
    [_dockButton cacheDisplayInRect:_dockButton.bounds toBitmapImageRep:bitmap];
    VERIFY([bitmap colorAtX:4 y:4].alphaComponent > 0.9);
    VERIFY(_dockButton.isAccessibilityElement && [_dockButton.accessibilityLabel isEqualToString:@"Dock Tree"]);
    VERIFY([_dockButton accessibilityPerformPress] && _tree.window == wh_macos_window(_main));
    VERIFY(_dockButton.hidden && ![_dockButton accessibilityPerformPress]);

    [self floatTree:nil];
    NSWindow *main = wh_macos_window(_main);
    VERIFY([main makeFirstResponder:_dockButton]);
    [_dockButton keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0
        timestamp:0 windowNumber:main.windowNumber context:nil characters:@" " charactersIgnoringModifiers:@" "
        isARepeat:NO keyCode:49]];
    VERIFY(_tree.window == wh_macos_window(_panel));
    [_dockButton keyUp:[NSEvent keyEventWithType:NSEventTypeKeyUp location:NSZeroPoint modifierFlags:0
        timestamp:0 windowNumber:main.windowNumber context:nil characters:@" " charactersIgnoringModifiers:@" "
        isARepeat:NO keyCode:49]];
    VERIFY(_tree.window == main && _dockButton.hidden);

    [self floatTree:nil];
    const NSPoint location = [_dockButton convertPoint:NSMakePoint(12, 12) toView:nil];
    [_dockButton mouseDown:[NSEvent mouseEventWithType:NSEventTypeLeftMouseDown location:location
        modifierFlags:0 timestamp:0 windowNumber:main.windowNumber context:nil eventNumber:6 clickCount:1 pressure:1]];
    VERIFY(_tree.window == wh_macos_window(_panel));
    [_dockButton mouseUp:[NSEvent mouseEventWithType:NSEventTypeLeftMouseUp location:location
        modifierFlags:0 timestamp:0 windowNumber:main.windowNumber context:nil eventNumber:7 clickCount:1 pressure:0]];
    VERIFY(_tree.window == main && _dockButton.hidden);
    return YES;
}
#endif

- (void)run {
    NSWindow *main = wh_macos_window(_main);
    id closing = [[NSNotificationCenter defaultCenter] addObserverForName:NSWindowWillCloseNotification
        object:main queue:nil usingBlock:^(NSNotification *note) { [NSApp stop:nil]; }];
    wh_window_set_shown(_main, true);
    [NSApp activate];
    wh_window_request_focus(_main);
    [main makeFirstResponder:_tree];
    [NSApp run];
    [[NSNotificationCenter defaultCenter] removeObserver:closing];
}
@end

int main(int argc, char **argv)
{
    @autoreleasepool {
        const BOOL windowSmoke = argc == 2 && strcmp(argv[1], "--smoke-test") == 0;
        const BOOL sortSmoke = argc == 2 && strcmp(argv[1], "--sort-tree-smoke-test") == 0;
        const BOOL sortEnglish = argc == 2 && strcmp(argv[1], "--sort-tree") == 0;
        const BOOL sortJapanese = argc == 2 && strcmp(argv[1], "--sort-tree-ja") == 0;
#ifdef RETAINED_UI_EXTERNAL_LIBRARIES
        const BOOL checkboxSmoke = argc == 2 && strcmp(argv[1], "--checkbox-smoke-test") == 0;
        const BOOL radioSmoke = argc == 2 && strcmp(argv[1], "--radio-smoke-test") == 0;
        const BOOL writeSettings = argc == 3 && strcmp(argv[1], "--write-test-settings") == 0;
        const BOOL restoreSettings = argc == 3 && strcmp(argv[1], "--restore-test-settings") == 0;
#else
        const BOOL checkboxSmoke = NO;
        const BOOL radioSmoke = NO;
        const BOOL writeSettings = NO;
        const BOOL restoreSettings = NO;
#endif
        const BOOL smoke = windowSmoke || sortSmoke || checkboxSmoke || radioSmoke || writeSettings || restoreSettings;
        [NSApplication sharedApplication];
        if (!smoke) [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        DemoWorkspace *workspace = [[DemoWorkspace alloc] initForSmokeTest:smoke];
        if (!workspace) {
            fputs("Could not create the AppKit/Reskia demo.\n", stderr);
            return 1;
        }
#ifdef RETAINED_UI_EXTERNAL_LIBRARIES
        if (writeSettings || restoreSettings) {
            NSString *path = [NSString stringWithUTF8String:argv[2]];
            const BOOL passed = writeSettings ? [workspace verifySettingsWrittenTo:path] : [workspace verifySettingsRestoredFrom:path];
            puts(passed ? (writeSettings ? "Passed: saved committed settings and canceled draft." :
                                           "Passed: restored settings with zero notifications.")
                        : "Failed: prototype settings persistence mismatch.");
            return passed ? 0 : 1;
        }
        if (radioSmoke) {
            const BOOL passed = [workspace verifyExternalRadio];
            puts(passed ? "Passed: classic radio pixels, selection, notifications, cancel and commit."
                        : "Failed: classic radio appearance or interaction mismatch.");
            return passed ? 0 : 1;
        }
        if (checkboxSmoke) {
            const BOOL passed = [workspace verifyExternalCheckbox];
            puts(passed ? "Passed: classic checkbox pixels, setting value and notifications."
                        : "Failed: classic checkbox appearance or interaction mismatch.");
            return passed ? 0 : 1;
        }
#endif
        if (windowSmoke) {
            const BOOL passed = [workspace verify];
            puts(passed ? "Passed: Clay, Reskia at 1x/2x, frame recovery, docked/floating menus and close focus restoration."
                        : "Failed: layout, overlay or two-window interaction mismatch.");
            return passed ? 0 : 1;
        }
        if (sortSmoke) {
            const BOOL passed = [workspace verifySortTree];
            puts(passed ? "Passed: docked English and floating Japanese Sort Tree cases."
                        : "Failed: Project Tree sort or menu lifetime mismatch.");
            return passed ? 0 : 1;
        }
        if ((sortEnglish || sortJapanese) && ![workspace useProjectTreeInJapanese:sortJapanese]) return 1;

        [workspace run];
    }
    return 0;
}
