#import <AppKit/AppKit.h>

#include "DragCursor.h"

namespace desktop {

const juce::MouseCursor& closedHandCursor() {
    static const juce::MouseCursor cursor = []() -> juce::MouseCursor {
        @autoreleasepool {
            NSCursor* hand = [NSCursor closedHandCursor];
            NSImage* source = hand.image;
            NSAffineTransform* retina = [NSAffineTransform transform];
            [retina scaleBy:2.0];
            if (CGImageRef pixels = [source CGImageForProposedRect:nullptr context:nil hints:@{NSImageHintCTM: retina}]) {
                NSBitmapImageRep* rep = [[NSBitmapImageRep alloc] initWithCGImage:pixels];
                NSData* png = [rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
                auto image = juce::ImageFileFormat::loadFrom(png.bytes, png.length);
#if !__has_feature(objc_arc)
                [rep release];
#endif
                if (image.isValid() && source.size.width > 0) {
                    const auto scale = image.getWidth() / source.size.width;
                    return {juce::ScaledImage(image, scale),
                            {juce::roundToInt(hand.hotSpot.x), juce::roundToInt(hand.hotSpot.y)}};
                }
            }
            return juce::MouseCursor::DraggingHandCursor;
        }
    }();
    return cursor;
}

}
