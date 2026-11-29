#import <AppKit/AppKit.h>
#import <objc/runtime.h>

#include <juce_gui_basics/juce_gui_basics.h>
#include "WindowBackingRepaint.h"

@interface ProducerBackingObserver : NSObject {
@public
    id token;
}
@end

@implementation ProducerBackingObserver
- (void)dealloc {
    if (token) {
        [[NSNotificationCenter defaultCenter] removeObserver:token];
        [token release];
    }
    [super dealloc];
}
@end

namespace desktop {

void observeWindowBackingChanges(juce::Component& component) {
    static char observerKey;
    auto* view = static_cast<NSView*>(component.getWindowHandle());
    auto* window = view.window;
    if (!window || objc_getAssociatedObject(view, &observerKey))
        return;

    const juce::Component::SafePointer<juce::Component> safeComponent(&component);
    auto* observer = [ProducerBackingObserver new];
    observer->token = [[[NSNotificationCenter defaultCenter]
        addObserverForName:NSWindowDidChangeBackingPropertiesNotification
                    object:window
                     queue:[NSOperationQueue mainQueue]
                usingBlock:^(NSNotification*) {
        // AppKit can temporarily stretch the old backing surface after a display change.
        if (safeComponent)
            safeComponent->repaint();
    }] retain];
    objc_setAssociatedObject(view, &observerKey, observer, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    [observer release];
}

}
