#import <AppKit/AppKit.h>

@interface PrototypeClassicControl : NSView
- (instancetype)initButtonWithFrame:(NSRect)frame activate:(void (^)(void))activate;
- (instancetype)initCheckboxWithFrame:(NSRect)frame checked:(BOOL)checked changed:(void (^)(BOOL))changed;
- (instancetype)initMetronomeWithFrame:(NSRect)frame selected:(NSInteger)selected
                                 changed:(void (^)(NSInteger))changed cancel:(void (^)(void))cancel;
- (void)setChecked:(BOOL)checked;
- (void)setControlEnabled:(BOOL)enabled;
- (NSInteger)selectedRadioIndex;
- (void)setSelectedRadioIndex:(NSInteger)index;
- (void)setRadioOptionAtIndex:(NSInteger)index enabled:(BOOL)enabled;
- (BOOL)verifyClassicAppearance;
@end
