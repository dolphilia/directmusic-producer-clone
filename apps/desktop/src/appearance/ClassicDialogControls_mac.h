#pragma once

#import <AppKit/AppKit.h>

#include "../sequence/SequenceRaster.h"

#include <functional>

@interface ProducerClassicDialogView : NSView
@end

namespace desktop {
NSView* hostForClassicDialog(NSView* peer);
bool snapshotClassicDialogView(NSView*, const char* path);
NSTextField* addClassicDialogLabel(NSView*, sequence::Rect, const char* caption);
float classicDialogCaptionHeight(std::string_view, float latinHeight = 11, float japaneseHeight = 9);
}

@protocol ProducerDocumentKeyEquivalent
- (BOOL)performDocumentKeyEquivalent:(NSEvent*)event;
@end

@interface ProducerClassicDialogButton : NSButton <ProducerDocumentKeyEquivalent> {
@public
    std::function<void()> redraw;
    std::function<void()> activate;
    std::function<void()> mousePress;
    BOOL hovered;
    BOOL pressed;
    BOOL preservesMouseFocus;
    BOOL activatesOnMouseDown;
    BOOL cyclesDocumentKeyViews;
@private
    NSTrackingArea* tracking;
    BOOL trackingClick;
}
- (void)invoke:(id)sender;
- (void)resetPointerTracking;
@end

@interface ProducerClassicDialogCheckBox : ProducerClassicDialogButton
@end

@interface ProducerRetainedClassicCheckBox : ProducerClassicDialogCheckBox
@end

@interface ProducerClassicExactButton : ProducerClassicDialogButton
@end

@interface ProducerClassicToolbarButton : ProducerClassicExactButton
@end

@interface ProducerClassicToolbarOptionButton : ProducerClassicToolbarButton {
@public
    std::function<void()> showOptions;
    BOOL opensOptionsOnRelease;
@private
    BOOL contextClick;
}
@end

@interface ProducerClassicDialogRadio : ProducerClassicExactButton
@end

@interface ProducerClassicDialogReadout : ProducerClassicExactButton {
@public
    std::function<std::string()> displayedValue;
}
@end

@interface ProducerClassicSpinButton : ProducerClassicExactButton {
    NSTimer* delayTimer;
    NSTimer* repeatTimer;
}
@property NSTimeInterval initialDelay;
@property NSTimeInterval repeatInterval;
- (void)stopRepeating;
@end

@interface ProducerClassicDialogCombo : ProducerClassicExactButton {
@public
    std::function<std::string()> selectedCaption;
    std::function<void()> openOnMouseDown;
}
@end

@interface ProducerClassicDialogChoice : ProducerClassicDialogCombo {
@public
    std::function<bool(unsigned, bool option)> choiceKey;
    std::function<void(desktop::sequence::Rect)> choiceContextMenu;
@private
    BOOL choiceExpanded;
    BOOL contextClick;
}
- (void)setChoiceExpanded:(BOOL)value;
@end

@interface ProducerClassicPropertySlider : NSSlider {
@public
    std::function<void(double, bool)> change;
    std::function<void()> redraw;
    std::function<bool()> resetOnControlClick;
    double valueStep, horizontalTrackInset;
@private
    double dragPosition;
    BOOL dragging;
}
@end
