#ifndef RETAINED_UI_MENU_ACCESSIBILITY_H
#define RETAINED_UI_MENU_ACCESSIBILITY_H

#import <AppKit/AppKit.h>
#include "ui.h"

@interface RetainedMenuAccessibility : NSObject
- (instancetype)initWithHost:(NSView *)host press:(BOOL (^)(UiId item))press;
/* A null frame withdraws the currently published menu. */
- (void)updateFromFrame:(const UiFrame *)frame;
@property(nonatomic, readonly) NSAccessibilityElement *root;
@property(nonatomic, readonly) NSAccessibilityElement *focused;
- (NSAccessibilityElement *)elementFor:(UiId)item;
@end

#endif
