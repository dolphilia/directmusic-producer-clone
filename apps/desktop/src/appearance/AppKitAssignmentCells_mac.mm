#import <AppKit/AppKit.h>

#include "AppKitAssignmentCells.h"
#include "ClassicDialogControls_mac.h"
#include "NativeAppKitWindow.h"

#include <utility>

using AssignmentGrid = desktop::AppKitAssignmentCells;
using AssignmentAddress = AssignmentGrid::Address;

@class ProducerAssignmentCellsView;

@interface ProducerAssignmentCellElement : NSAccessibilityElement {
@public
    ProducerAssignmentCellsView* owner;
    AssignmentGrid::Cell cell;
}
@end

@interface ProducerAssignmentCellsView : NSView <ProducerDocumentKeyEquivalent> {
@public
    AssignmentGrid::Actions actions;
    NSMutableArray<ProducerAssignmentCellElement*>* cells;
    std::optional<AssignmentAddress> hovered, pressed, focused;
}
- (void)clearCells;
- (void)setCells:(const std::vector<AssignmentGrid::Cell>&)model;
- (std::optional<AssignmentAddress>)addressAt:(NSPoint)point;
- (void)focusCell:(AssignmentAddress)address;
- (void)showMenuFor:(AssignmentAddress)address at:(desktop::sequence::Point)point;
@end

namespace {
NSRect rect(desktop::sequence::Rect area) { return NSMakeRect(area.x, area.y, area.width, area.height); }
}

@implementation ProducerAssignmentCellElement
- (BOOL)isAccessibilityElement { return owner != nil; }
- (BOOL)isAccessibilityEnabled { return owner != nil; }
- (NSAccessibilityRole)accessibilityRole { return NSAccessibilityButtonRole; }
- (NSString*)accessibilityTitle { return [NSString stringWithUTF8String:cell.title.c_str()]; }
- (NSString*)accessibilityLabel { return self.accessibilityTitle; }
- (id)accessibilityParent { return owner; }
- (NSRect)accessibilityFrame {
    if (!owner) return NSZeroRect;
    return [owner.window convertRectToScreen:[owner convertRect:rect(cell.frame) toView:nil]];
}
- (BOOL)isAccessibilityFocused {
    return owner && owner.window.firstResponder == owner && owner->focused == cell.address;
}
- (void)setAccessibilityFocused:(BOOL)value {
    if (value && owner) [owner focusCell:cell.address];
}
- (BOOL)accessibilityPerformPress {
    if (!owner) return NO;
    const auto invoke = owner->actions.activate;
    const auto address = cell.address;
    [owner focusCell:address];
    invoke(address);
    return YES;
}
- (BOOL)accessibilityPerformShowMenu {
    if (!owner) return NO;
    const auto frame = desktop::NativeAppKitWindow::viewBoundsOnScreen(owner, cell.frame);
    [owner showMenuFor:cell.address at:{frame.x + frame.width / 2, frame.y + frame.height / 2}];
    return YES;
}
@end

@implementation ProducerAssignmentCellsView
- (instancetype)initWithFrame:(NSRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        cells = [NSMutableArray new];
        auto* tracking = [[NSTrackingArea alloc] initWithRect:NSZeroRect options:NSTrackingInVisibleRect
            | NSTrackingActiveInKeyWindow | NSTrackingMouseEnteredAndExited | NSTrackingMouseMoved owner:self userInfo:nil];
        [self addTrackingArea:tracking];
        [tracking release];
    }
    return self;
}
- (void)dealloc {
    [self clearCells];
    [cells release];
    [super dealloc];
}
- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstResponder { return cells.count > 0; }
- (BOOL)isAccessibilityElement { return cells.count > 0; }
- (NSAccessibilityRole)accessibilityRole { return NSAccessibilityGroupRole; }
- (NSString*)accessibilityLabel { return @"Tool assignment controls"; }
- (NSArray*)accessibilityChildren { return cells; }
- (id)accessibilityFocusedUIElement {
    for (ProducerAssignmentCellElement* element in cells)
        if (focused == element->cell.address) return element;
    return self;
}
- (void)clearCells {
    for (ProducerAssignmentCellElement* element in cells) element->owner = nil;
    [cells removeAllObjects];
}
- (void)setCells:(const std::vector<AssignmentGrid::Cell>&)model {
    bool sameAddresses = cells.count == model.size();
    for (std::size_t index = 0; sameAddresses && index < model.size(); ++index)
        sameAddresses = cells[index]->cell.address == model[index].address;
    if (sameAddresses) {
        for (std::size_t index = 0; index < model.size(); ++index) {
            auto* element = cells[index];
            const auto changedTitle = element->cell.title != model[index].title;
            element->cell = model[index];
            if (changedTitle) NSAccessibilityPostNotification(element, NSAccessibilityTitleChangedNotification);
        }
    } else {
        [self clearCells];
        for (const auto& item : model) {
            auto* element = [[[ProducerAssignmentCellElement alloc] init] autorelease];
            element->owner = self;
            element->cell = item;
            [cells addObject:element];
        }
        NSAccessibilityPostNotification(self, NSAccessibilityLayoutChangedNotification);
    }
    const auto point = [self convertPoint:self.window.mouseLocationOutsideOfEventStream fromView:nil];
    hovered = [self addressAt:point];
}
- (BOOL)becomeFirstResponder {
    if (![super becomeFirstResponder]) return NO;
    if (!focused && cells.count > 0) focused = cells.firstObject->cell.address;
    actions.redraw();
    return YES;
}
- (BOOL)resignFirstResponder {
    if (![super resignFirstResponder]) return NO;
    pressed.reset();
    actions.redraw();
    return YES;
}
- (void)focusCell:(AssignmentAddress)address {
    const bool changed = focused != address || self.window.firstResponder != self;
    focused = address;
    [self.window makeFirstResponder:self];
    if (changed) {
        actions.redraw();
        NSAccessibilityPostNotification(self.accessibilityFocusedUIElement, NSAccessibilityFocusedUIElementChangedNotification);
    }
}
- (std::optional<AssignmentAddress>)addressAt:(NSPoint)point {
    for (ProducerAssignmentCellElement* element in cells)
        if (NSPointInRect(point, rect(element->cell.frame))) return element->cell.address;
    return std::nullopt;
}
- (std::optional<AssignmentAddress>)addressAtEvent:(NSEvent*)event {
    return [self addressAt:[self convertPoint:event.locationInWindow fromView:nil]];
}
- (void)showMenuFor:(AssignmentAddress)address at:(desktop::sequence::Point)point {
    [self focusCell:address];
    actions.contextMenu(address, point);
}
- (void)rightMouseDown:(NSEvent*)event {
    if (const auto target = [self addressAtEvent:event]) {
        const auto local = [self convertPoint:event.locationInWindow fromView:nil];
        const auto screen = desktop::NativeAppKitWindow::viewBoundsOnScreen(self,
            {static_cast<float>(local.x), static_cast<float>(local.y), 1, 1});
        [self showMenuFor:*target at:{screen.x, screen.y}];
    } else [super rightMouseDown:event];
}
- (void)mouseDown:(NSEvent*)event {
    if (event.modifierFlags & NSEventModifierFlagControl) {
        [self rightMouseDown:event];
        return;
    }
    pressed = [self addressAtEvent:event];
    if (pressed) [self focusCell:*pressed];
    else [self.window makeFirstResponder:self];
    actions.redraw();
}
- (void)mouseUp:(NSEvent*)event {
    const auto original = std::exchange(pressed, {});
    actions.redraw();
    if (original && original == [self addressAtEvent:event]) actions.activate(*original);
}
- (void)mouseMoved:(NSEvent*)event {
    const auto item = [self addressAtEvent:event];
    if (item == hovered) return;
    hovered = item;
    actions.redraw();
}
- (void)mouseDragged:(NSEvent*)event { [self mouseMoved:event]; }
- (void)mouseEntered:(NSEvent*)event { [self mouseMoved:event]; }
- (void)mouseExited:(NSEvent*)event {
    (void)event;
    if (!hovered) return;
    hovered.reset();
    actions.redraw();
}
- (void)scrollWheel:(NSEvent*)event {
    const auto flags = event.modifierFlags;
    const auto skip = NSEventModifierFlagOption | NSEventModifierFlagControl | NSEventModifierFlagCommand;
    if (!(flags & skip)) {
        const auto precise = event.hasPreciseScrollingDeltas;
        const auto scale = precise ? 0.5f / 256.0f : 10.0f / 256.0f;
        const auto x = static_cast<float>(precise ? event.scrollingDeltaX : event.deltaX) * scale;
        const auto y = static_cast<float>(precise ? event.scrollingDeltaY : event.deltaY) * scale;
        if (actions.scroll(x, y, (flags & NSEventModifierFlagShift) != 0)) return;
    }
    [super scrollWheel:event];
}
- (BOOL)performDocumentKeyEquivalent:(NSEvent*)event {
    const auto modifiers = NSEventModifierFlagOption | NSEventModifierFlagControl | NSEventModifierFlagCommand
        | NSEventModifierFlagShift;
    if (!focused || self.window.firstResponder != self || (event.modifierFlags & modifiers)) return NO;
    if (event.keyCode != 36 && event.keyCode != 49 && event.keyCode != 76) return NO;
    actions.activate(*focused);
    return YES;
}
- (void)keyDown:(NSEvent*)event {
    using Navigation = AssignmentGrid::Navigation;
    if ([self performDocumentKeyEquivalent:event]) return;
    const auto flags = event.modifierFlags;
    const auto skip = NSEventModifierFlagOption | NSEventModifierFlagControl | NSEventModifierFlagCommand;
    if (focused && !(flags & skip)) {
        std::optional<Navigation> direction;
        const auto backwards = (flags & NSEventModifierFlagShift) != 0;
        switch (event.keyCode) {
            case 48: direction = backwards ? Navigation::previous : Navigation::next; break;
            case 123: direction = Navigation::left; break;
            case 124: direction = Navigation::right; break;
            case 125: direction = Navigation::down; break;
            case 126: direction = Navigation::up; break;
            case 53:
                if (pressed) {
                    pressed.reset();
                    actions.redraw();
                    return;
                }
                break;
        }
        if (direction) {
            if (const auto next = actions.navigate(*focused, *direction)) [self focusCell:*next];
            else if (event.keyCode == 48) actions.leave(backwards);
            return;
        }
    }
    [super keyDown:event];
}
@end

namespace desktop {

struct AppKitAssignmentCells::Impl {
    explicit Impl(Actions actions) : view([[ProducerAssignmentCellsView alloc] initWithFrame:NSZeroRect]) {
        view->actions = std::move(actions);
    }
    ~Impl() {
        [view removeFromSuperview];
        [view release];
    }
    ProducerAssignmentCellsView* view;
};

AppKitAssignmentCells::AppKitAssignmentCells(Actions actions) : impl_(std::make_unique<Impl>(std::move(actions))) {}
AppKitAssignmentCells::~AppKitAssignmentCells() = default;

void AppKitAssignmentCells::attach(void* host, sequence::Rect frame) {
    auto* parent = static_cast<NSView*>(host);
    auto* view = impl_->view;
    view.frame = rect(frame);
    if (view.superview != parent) [parent addSubview:view positioned:NSWindowAbove relativeTo:nil];
}

void AppKitAssignmentCells::detach() {
    auto* view = impl_->view;
    [view removeFromSuperview];
    view->hovered.reset();
    view->pressed.reset();
    [view clearCells];
}

void AppKitAssignmentCells::setCells(std::vector<Cell> cells) { [impl_->view setCells:cells]; }
void AppKitAssignmentCells::focus() { [impl_->view.window makeFirstResponder:impl_->view]; }
bool AppKitAssignmentCells::focused() const { return impl_->view.window.firstResponder == impl_->view; }
void* AppKitAssignmentCells::nativeView() const { return impl_->view; }

bool AppKitAssignmentCells::highlighted(Address address) const {
    const auto* view = impl_->view;
    return view->hovered == address || (view->focused == address && focused());
}

} // namespace desktop
