#include "NativeIconAssets.h"

#include "ClassicButtonPaint.h"

#import <AppKit/AppKit.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <string_view>
#include <tuple>

namespace desktop {
namespace {

void applyVariant(NSXMLElement* element, NSString* fill, NSString* stroke, bool showOpenFlap) {
    const auto recolour = [element](NSString* attribute, NSString* variant) {
        auto* next = [element attributeForName:variant];
        if (!next) return;
        if (auto* current = [element attributeForName:attribute]) current.stringValue = next.stringValue;
        else [element addAttribute:[NSXMLNode attributeWithName:attribute stringValue:next.stringValue]];
    };
    if (fill) recolour(@"fill", fill);
    if (stroke) recolour(@"stroke", stroke);
    if (showOpenFlap && [[[element attributeForName:@"id"] stringValue] isEqualToString:@"open-flap"])
        [element removeAttributeForName:@"display"];
    for (NSXMLNode* child in element.children)
        if (child.kind == NSXMLElementKind) applyVariant(static_cast<NSXMLElement*>(child), fill, stroke, showOpenFlap);
}

std::string loadIcon(const char* group, const char* name, IconState state, bool showOpenFlap) {
    @autoreleasepool {
        auto* directory = [@"icons/" stringByAppendingString:[NSString stringWithUTF8String:group]];
        auto* path = [NSBundle.mainBundle URLForResource:[NSString stringWithUTF8String:name]
                                           withExtension:@"svg" subdirectory:directory];
        if (!path) return {};
        auto* svg = [NSData dataWithContentsOfURL:path];
        if (svg.length == 0) return {};
        if (state == IconState::normal && !showOpenFlap)
            return {static_cast<const char*>(svg.bytes), svg.length};

        auto* doc = [[[NSXMLDocument alloc] initWithData:svg
            options:NSXMLNodeLoadExternalEntitiesNever error:nullptr] autorelease];
        if (!doc.rootElement) return {};
        NSString* fill = nil;
        NSString* stroke = nil;
        if (state != IconState::normal) {
            fill = state == IconState::disabled ? @"data-disabled-fill" : @"data-retained-fill";
            stroke = state == IconState::disabled ? @"data-disabled-stroke" : @"data-retained-stroke";
        }
        applyVariant(doc.rootElement, fill, stroke, showOpenFlap);
        auto* rendered = [doc XMLDataWithOptions:0];
        if (!rendered.length) return {};
        return {static_cast<const char*>(rendered.bytes), rendered.length};
    }
}

const std::string& cachedIcon(const char* group, const char* name, IconState state, bool showOpenFlap = false) {
    using Key = std::tuple<std::string, std::string, IconState, bool>;
    static std::map<Key, std::string> icons;
    const auto [it, inserted] = icons.try_emplace(Key{group, name, state, showOpenFlap});
    if (inserted) it->second = loadIcon(group, name, state, showOpenFlap);
    return it->second;
}

NSCursor* createCursorFromPixels(CGImageRef pixels, NSSize size, NSPoint hotspot) {
    auto* bitmap = [[NSBitmapImageRep alloc] initWithCGImage:pixels];
    if (!bitmap) return nil;
    bitmap.size = size;
    auto* image = [[NSImage alloc] initWithSize:size];
    [image addRepresentation:bitmap];
    [bitmap release];
    auto* cursor = [[NSCursor alloc] initWithImage:image hotSpot:hotspot];
    [image release];
    return cursor;
}

}

void* createAppKitAssetCursor(const char* asset, int width, int height, int hotspotX, int hotspotY) {
    if (width <= 0 || height <= 0) return nullptr;
    const auto& source = cachedIcon("cursors", asset, IconState::normal);
    if (source.empty()) return nullptr;

    constexpr int scale = 2;
    const sequence::Rect bounds{0, 0, static_cast<float>(width), static_cast<float>(height)};
    sequence::Raster raster;
    bool drawn = false;
    if (!raster.update(width, height, scale, bounds,
            [&](auto& painter) { drawn = painter.svg(bounds, source); }) || !drawn) return nullptr;
    const auto pixels = raster.copyImage(bounds);
    if (!pixels) return nullptr;

    auto* cursor = createCursorFromPixels(pixels, NSMakeSize(width, height), NSMakePoint(hotspotX, hotspotY));
    CGImageRelease(pixels);
    const auto* trace = std::getenv("PRODUCER_RESKIA_TRACE");
    if (cursor && trace && std::string_view(trace) == "1")
        std::fprintf(stderr, "Icon %s: Reskia CPU raster, AppKit cursor\n", asset);
    return cursor;
}

void* createAppKitClosedHandCursor() {
    auto* hand = NSCursor.closedHandCursor;
    auto* image = hand.image;
    auto* retina = [NSAffineTransform transform];
    [retina scaleBy:2.0];
    const auto pixels = [image CGImageForProposedRect:nullptr context:nil hints:@{NSImageHintCTM: retina}];
    const auto width = image.size.width;
    if (!pixels || width <= 0) return [hand retain];
    const auto size = NSMakeSize(width, CGImageGetHeight(pixels) * width / CGImageGetWidth(pixels));
    const auto hotspot = NSMakePoint(std::round(hand.hotSpot.x), std::round(hand.hotSpot.y));
    if (auto* cursor = createCursorFromPixels(pixels, size, hotspot)) return cursor;
    return [hand retain];
}

void paintTreeIcon(sequence::Painter& painter, sequence::Rect bounds, const char* name, bool disabled, bool showOpenFlap) {
    if (!name || bounds.intersect(painter.dirty()).empty()) return;
    painter.svg(bounds, cachedIcon("tree", name, disabled ? IconState::disabled : IconState::normal, showOpenFlap));
}

void paintToolbarIcon(sequence::Painter& painter, sequence::Rect bounds, const char* name, IconState state) {
    if (!name || bounds.intersect(painter.dirty()).empty()) return;
    painter.svg(bounds, cachedIcon("toolbar", name, state));
}

void paintToolbarControl(sequence::Painter& painter, sequence::Rect bounds, const char* icon, const std::string& caption,
                         bool enabled, bool hovered, bool pressed, bool focused) {
    if (!icon) {
        paintClassicButton(painter, bounds, {caption, 11, enabled, hovered, pressed, false, focused, 0, 0.7f});
        return;
    }
    const auto side = std::min(bounds.width, bounds.height);
    const sequence::Rect face{bounds.x + std::floor((bounds.width - side) / 2),
        bounds.y + std::floor((bounds.height - side) / 2), side, side};
    if (hovered || pressed) paintClassicButtonFace(painter, face, {.enabled = enabled, .hovered = hovered, .pressed = pressed});
    if (focused) painter.outline({face.x + 2, face.y + 2, side - 4, side - 4}, 0xff245887);
    const auto shift = pressed ? 1 : 0;
    paintToolbarIcon(painter, {bounds.x + std::trunc((bounds.width - 16) / 2) + shift,
        bounds.y + std::trunc((bounds.height - 16) / 2) + shift, 16, 16}, icon,
        enabled ? IconState::normal : IconState::disabled);
}

void paintWaveZoom(sequence::Painter& painter, sequence::Rect bounds, bool zoomIn, bool enabled,
                   bool hovered, bool pressed, bool focused) {
    if (bounds.intersect(painter.dirty()).empty()) return;
    const auto side = std::min(bounds.width, bounds.height);
    const sequence::Rect face{bounds.x + std::floor((bounds.width - side) / 2),
        bounds.y + std::floor((bounds.height - side) / 2), side, side};
    pressed = enabled && pressed;
    if (enabled && (hovered || pressed)) paintClassicButtonFace(painter, face, {{}, 11, true, false, pressed});
    if (focused) painter.outline({face.x + 2, face.y + 2, side - 4, side - 4}, 0xff245887);
    const auto offset = pressed ? 1 : 0;
    const auto x = bounds.x + static_cast<int>(bounds.width - 16) / 2 + offset;
    const auto y = bounds.y + static_cast<int>(bounds.height - 16) / 2 + offset;
    painter.clip(bounds, [&] {
        paintToolbarIcon(painter, {x, y, 16, 16}, zoomIn ? "zoom-in" : "zoom-out",
            enabled ? IconState::normal : IconState::disabled);
    });
}

}
