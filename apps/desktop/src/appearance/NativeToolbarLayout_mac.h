#pragma once

#import <AppKit/AppKit.h>

#include "../sequence/SequenceView.h"

namespace desktop {

inline NSRect toolbarRect(sequence::Rect rect) {
    return NSMakeRect(rect.x, rect.y, rect.width, rect.height);
}

inline sequence::Rect toolbarRegion(NSRect rect) {
    return {static_cast<float>(rect.origin.x), static_cast<float>(rect.origin.y),
        static_cast<float>(rect.size.width), static_cast<float>(rect.size.height)};
}

inline NSRect visibleToolbarControl(NSView* control) {
    return NSIntersectionRect(control.bounds, control.visibleRect);
}

inline bool placeToolbarContent(NSView* anchor, NSView* clip, NSView* content,
                                sequence::Rect frame, sequence::Rect visible, bool insideHost) {
    auto* parent = insideHost ? anchor : static_cast<NSView*>(sequence::hostForNativeControls(anchor));
    if (!parent) parent = anchor;
    if (!parent.window || frame.empty() || visible.empty()) return false;
    const auto bounds = [anchor convertRect:toolbarRect(frame) toView:parent];
    clip.frame = NSIntersectionRect(bounds, [anchor convertRect:toolbarRect(visible) toView:parent]);
    if (clip.superview != parent)
        [parent addSubview:clip positioned:NSWindowAbove relativeTo:nil];
    content.frame = [parent convertRect:bounds toView:clip];
    return true;
}

}
