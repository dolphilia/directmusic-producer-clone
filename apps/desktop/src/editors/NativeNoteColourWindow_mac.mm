#include "NativeNoteColourWindow.h"

#include "../appearance/AppKitModalWindow.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/NativeToolbarLayout_mac.h"
#include "../appearance/PropertyNumberInput.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <utility>
#include <vector>

@interface ProducerNoteColourInput : NSView {
@public
    std::function<void(NSPoint, bool started)> position;
    std::function<void()> releasePointer, focusChanged;
    std::function<bool(unsigned)> navigate;
    NSRect crosshair;
    NSString* accessibilityName;
}
@end

@implementation ProducerNoteColourInput
- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)isAccessibilityElement { return accessibilityName != nil && self.window != nil && !self.hidden; }
- (NSString*)accessibilityRole { return NSAccessibilityGroupRole; }
- (NSString*)accessibilityTitle { return accessibilityName; }
- (BOOL)becomeFirstResponder {
    if (focusChanged) focusChanged();
    return [super becomeFirstResponder];
}
- (BOOL)resignFirstResponder {
    if (focusChanged) focusChanged();
    return [super resignFirstResponder];
}
- (void)resetCursorRects {
    if (!NSIsEmptyRect(crosshair)) [self addCursorRect:crosshair cursor:NSCursor.crosshairCursor];
}
- (void)mouseDown:(NSEvent*)event {
    if (position) position([self convertPoint:event.locationInWindow fromView:nil], true);
}
- (void)mouseDragged:(NSEvent*)event {
    if (position) position([self convertPoint:event.locationInWindow fromView:nil], false);
}
- (void)mouseUp:(NSEvent*)event {
    (void)event;
    if (releasePointer) releasePointer();
}
- (void)keyDown:(NSEvent*)event {
    constexpr auto modifiers = NSEventModifierFlagCommand | NSEventModifierFlagControl |
        NSEventModifierFlagOption | NSEventModifierFlagShift;
    if (!(event.modifierFlags & modifiers) && navigate && navigate(event.keyCode)) return;
    [super keyDown:event];
}
@end

@interface ProducerNoteColourSwatch : ProducerClassicExactButton
@end

@implementation ProducerNoteColourSwatch
- (BOOL)acceptsFirstResponder { return NO; }
- (NSString*)accessibilityValue { return self.state == NSControlStateValueOn ? @"On" : @"Off"; }
@end

@interface ProducerNoteColourCaption : NSView {
@public
    NSString* text;
}
@end

@implementation ProducerNoteColourCaption
- (BOOL)isAccessibilityElement { return self.window != nil; }
- (BOOL)isAccessibilityEnabled { return YES; }
- (NSString*)accessibilityRole { return NSAccessibilityStaticTextRole; }
- (NSString*)accessibilityValue { return text; }
- (NSView*)hitTest:(NSPoint)point { (void)point; return nil; }
@end

@interface ProducerNoteColourSlider : ProducerNoteColourInput {
@public
    int value;
    NSString* name;
    std::function<void(int)> apply;
}
@end

@implementation ProducerNoteColourSlider
- (BOOL)isAccessibilityElement { return self.window != nil && !NSIsEmptyRect(self.visibleRect); }
- (BOOL)isAccessibilityEnabled { return YES; }
- (NSString*)accessibilityTitle { return name; }
- (NSString*)accessibilityRole { return NSAccessibilitySliderRole; }
- (NSString*)accessibilityValue { return [NSString stringWithFormat:@"%02X",value]; }
- (NSNumber*)accessibilityMinValue { return @0; }
- (NSNumber*)accessibilityMaxValue { return @255; }
- (BOOL)accessibilityPerformIncrement { apply(value + 1); return YES; }
- (BOOL)accessibilityPerformDecrement { apply(value - 1); return YES; }
- (void)setAccessibilityValue:(id)newValue {
    if ([newValue isKindOfClass:NSString.class]) {
        unsigned channel;
        auto* scanner = [NSScanner scannerWithString:newValue];
        if ([scanner scanHexInt:&channel] && scanner.isAtEnd) apply(static_cast<int>(std::min(channel,255u)));
    } else if ([newValue respondsToSelector:@selector(doubleValue)] && std::isfinite([newValue doubleValue]))
        apply(static_cast<int>(std::lround(std::clamp([newValue doubleValue], 0.0, 255.0))));
}
- (BOOL)isAccessibilityFocused { return self.window.firstResponder == self; }
- (void)setAccessibilityFocused:(BOOL)focus { if (focus) [self.window makeFirstResponder:self]; }
@end

namespace desktop {
namespace {

using sequence::Rect;
constexpr int expandedWidth = 513;
constexpr Rect basicCaption{8,5,160,17}, customCaption{8,196,160,17};
constexpr Rect basicFrame{9,24,237,150}, customFrame{9,216,237,50};
constexpr Rect pickerFrame{262,8,241,297};
constexpr Rect spectrum{9,43,187,175}, hueStrip{210,43,22,175};
constexpr Rect spectrumHit{4,38,197,185}, hueHit{205,38,32,185};
constexpr float trackInset = 10;
constexpr std::array<const char*,3> channelNames{"red","green","blue"};
constexpr std::array<std::uint32_t,48> basicColours{
    0xff8080,0xffff80,0x80ff80,0x00ff80,0x80ffff,0x0080ff,0xff80c0,0xff80ff,
    0xff0000,0xffff00,0x80ff00,0x00ff40,0x00ffff,0x0080c0,0x8080c0,0xff00ff,
    0x804040,0xff8040,0x00ff00,0x008080,0x004080,0x8080ff,0x800040,0xff0080,
    0x800000,0xff8000,0x008000,0x008040,0x0000ff,0x0000a0,0x800080,0x8000ff,
    0x400000,0x804000,0x004000,0x004040,0x000080,0x000040,0x400040,0x800080,
    0x000000,0x808000,0x808040,0x808080,0x408080,0xc0c0c0,0x400040,0xffffff};

Rect paletteCell(std::size_t i) { return {float(i % 8) * 30,float(i / 8) * 25,27,24}; }
Rect channelField(std::size_t i) { return {48,223+float(i)*23,80,21}; }
Rect channelTrack(std::size_t i) { return {128,channelField(i).y,94,21}; }

std::string hex(std::uint32_t colour, int digits) {
    char text[10];
    std::snprintf(text,sizeof(text),"%0*X",digits,colour);
    return text;
}

unsigned component(std::uint32_t colour, std::size_t i) { return (colour >> ((2 - i) * 8)) & 255; }

std::uint32_t rgbFromPicker(float hue, float saturation, float brightness) {
    const float sector = (hue - std::floor(hue)) * 6;
    const auto index = static_cast<std::size_t>(sector) % 6;
    const auto fraction = sector - std::floor(sector);
    const auto maximum = brightness * 255;
    const auto minimum = maximum * (1 - saturation);
    const auto rising = maximum * (1 - saturation * (1 - fraction));
    const auto falling = maximum * (1 - saturation * fraction);
    const std::array<std::array<float,3>,6> channels{{
        {maximum,rising,minimum},{falling,maximum,minimum},{minimum,maximum,rising},
        {minimum,falling,maximum},{rising,minimum,maximum},{maximum,minimum,falling}}};
    const auto byte = [](float channel) { return static_cast<std::uint32_t>(std::nearbyint(channel)); };
    return (byte(channels[index][0]) << 16) | (byte(channels[index][1]) << 8) | byte(channels[index][2]);
}

void ring(sequence::Painter& painter, float x, float y, float radius, std::uint32_t colour) {
    std::array<sequence::Point,33> points;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const auto at = 2 * std::numbers::pi_v<float> * float(i) / 32;
        points[i] = {x + radius * std::cos(at), y + radius * std::sin(at)};
    }
    painter.stroke(points,1,colour);
}

void configureButton(ProducerClassicExactButton* button) {
    button.buttonType = NSButtonTypeMomentaryPushIn;
    button.focusRingType = NSFocusRingTypeNone;
    button.target = button;
    button.action = @selector(invoke:);
}

class Palette {
public:
    Palette(Rect frame, std::span<const std::uint32_t> colours, bool custom,
            std::function<void(std::uint32_t)> apply, std::function<void(Rect)> redraw)
        : colours_(colours), frame_(frame), custom_(custom), apply_(std::move(apply)), redraw_(std::move(redraw)) {
        pane_.frame = toolbarRect(frame);
        pane_->accessibilityName = custom ? @"Custom color" : @"Basic color";
        pane_->focusChanged = [this] { redraw_(frame_); };
        pane_->navigate = [this](unsigned key) { return navigate(key); };
        for (std::size_t i = 0; i < colours.size(); ++i) {
            auto* button = [ProducerNoteColourSwatch new];
            configureButton(button);
            button->preservesMouseFocus = YES;
            button.frame = toolbarRect(paletteCell(i));
            button->activate = [this,i] { focus(); choose(static_cast<int>(i)); };
            [pane_ addSubview:button];
            [button release];
            swatches_.push_back(button);
            refresh(i);
        }
    }

    ~Palette() {
        [pane_ removeFromSuperview];
        [pane_ release];
    }

    ProducerNoteColourInput* view() const { return pane_; }
    void focus() const { [pane_.window makeFirstResponder:pane_]; }
    int selected() const { return selected_; }
    void select(int index) {
        const int previous = std::exchange(selected_,index);
        if (previous >= 0) refresh(static_cast<std::size_t>(previous));
        if (index >= 0) refresh(static_cast<std::size_t>(index));
        redraw_(frame_);
    }

    void refresh(std::size_t index) {
        auto name = std::string(custom_ ? "Custom color " + std::to_string(index + 1) : "Basic color");
        name += " #" + hex(colours_[index],6);
        auto* button = swatches_[index];
        button.title = [NSString stringWithUTF8String:name.c_str()];
        button.state = static_cast<int>(index) == selected_ ? NSControlStateValueOn : NSControlStateValueOff;
    }

    void paint(sequence::Painter& painter) const {
        for (std::size_t i = 0; i < colours_.size(); ++i) {
            auto cell = paletteCell(i);
            cell.x += frame_.x;
            cell.y += frame_.y;
            const Rect swatch{cell.x+3,cell.y+2,cell.width-6,cell.height-4};
            painter.fill(swatch,0xff000000 | colours_[i]);
            painter.fill({swatch.x,swatch.y,swatch.width,1},0xff737373);
            painter.fill({swatch.x,swatch.y,1,swatch.height},0xff737373);
            painter.fill({swatch.x,swatch.bottom()-1,swatch.width,1},0xffffffff);
            if (static_cast<int>(i) != selected_) continue;
            painter.outline({swatch.x-1,swatch.y-1,swatch.width+2,swatch.height+2},0xff000000);
            if (pane_.window.firstResponder == pane_) paintClassicFocusDots(painter,cell,0xff000000);
        }
    }

private:
    void choose(int index) {
        select(index);
        apply_(colours_[static_cast<std::size_t>(index)]);
    }

    bool navigate(unsigned key) {
        const int last = static_cast<int>(colours_.size())-1;
        int step = 0;
        switch (key) {
            case 115: choose(0); return true;
            case 119: choose(last); return true;
            case 123: step = -1; break;
            case 124: step = 1; break;
            case 125: step = 8; break;
            case 126: step = -8; break;
            case 49: break;
            default: return false;
        }
        choose(selected_ < 0 ? 0 : std::clamp(selected_+step,0,last));
        return true;
    }

    std::span<const std::uint32_t> colours_;
    Rect frame_;
    bool custom_;
    int selected_ = -1;
    std::function<void(std::uint32_t)> apply_;
    std::function<void(Rect)> redraw_;
    ProducerNoteColourInput* pane_ = [ProducerNoteColourInput new];
    std::vector<ProducerClassicExactButton*> swatches_;
};

}

struct NativeNoteColourWindow::Impl {
    enum class Drag { none, spectrum, hue };
    Swatches& colours;
    std::uint32_t rgb;
    float hue = 0, saturation = 0, brightness = 1;
    Drag drag = Drag::none;
    bool expanded = false, detaching = false;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    ProducerNoteColourInput* picker = [ProducerNoteColourInput new];
    ProducerClassicExactButton* define = [ProducerClassicExactButton new];
    ProducerClassicExactButton* ok = [ProducerClassicExactButton new];
    ProducerClassicExactButton* cancel = [ProducerClassicExactButton new];
    ProducerClassicExactButton* add = [ProducerClassicExactButton new];
    std::array<ProducerNoteColourSlider*,3> sliders{};
    std::array<std::unique_ptr<PropertyNumberInput>,4> fields;
    id keys = nil;
    sequence::View form{[this](auto& painter) { paintForm(painter); }, {
        .unavailableMessage="Note colors unavailable",
        .failureVariable="PRODUCER_NOTE_COLOUR_FORM_SURFACE_FAILURE", .surfaceName="Note color form",
        .stackBelowSubviews=true}};
    sequence::View spectrumSurface{[this](auto& painter) { paintPicker(painter); }, {
        .unavailableMessage="Custom colors unavailable",
        .failureVariable="PRODUCER_NOTE_COLOUR_PICKER_SURFACE_FAILURE", .surfaceName="Custom note colors",
        .stackBelowSubviews=true}};
    Palette basic{basicFrame,basicColours,false,
        [this](auto colour){custom.select(-1); setColour(colour);},[this](auto area){form.invalidate(area);}};
    Palette custom{customFrame,colours,true,
        [this](auto colour){basic.select(-1); setColour(colour);},[this](auto area){form.invalidate(area);}};
    AppKitModalWindow window;

    Impl(std::uint32_t initial, Swatches& swatches) : colours(swatches), rgb(initial & 0xffffff) {
        [root addSubview:basic.view()];
        [root addSubview:custom.view()];
        addCaption(basicCaption,@"Basic colors:");
        addCaption(customCaption,@"Custom colors:");
        setButton(define,@"Define Custom Colors >>",{8,278,242,25},[this]{expand();});
        setButton(ok,@"OK",{8,309,77,26},[this]{accept();});
        setButton(cancel,@"Cancel",{92,309,77,26},[this]{window.finish(0);});
        setButton(add,@"Add to Custom Colors",{262,309,241,26},[this]{addColour();});
        add.hidden = picker.hidden = YES;
        picker.frame = toolbarRect(pickerFrame);
        picker->accessibilityName = @"Custom color spectrum";
        picker->crosshair = toolbarRect(spectrumHit);
        picker->position = [this](NSPoint point,bool started){movePicker(point,started);};
        picker->releasePointer = [this]{drag=Drag::none;};
        [root addSubview:picker];
        NSString* const titles[]{@"red",@"green",@"blue"};
        for (std::size_t i = 0; i < sliders.size(); ++i) {
            auto* slider = [ProducerNoteColourSlider new];
            sliders[i] = slider;
            slider.frame = toolbarRect(channelTrack(i));
            slider->name = titles[i];
            slider->apply = [this,i](int value){setChannel(i,value);};
            slider->focusChanged = [this,i]{spectrumSurface.invalidate(channelTrack(i));};
            slider->position = [slider](NSPoint point,bool started){
                if (started) [slider.window makeFirstResponder:slider];
                const auto width=NSWidth(slider.bounds)-2*trackInset;
                slider->apply(static_cast<int>(std::lround(std::clamp((point.x-trackInset)/width,0.0,1.0)*255)));
            };
            slider->navigate = [slider](unsigned key){
                switch(key){
                    case 123: case 125: slider->apply(slider->value-1); return true;
                    case 124: case 126: slider->apply(slider->value+1); return true;
                    case 115: slider->apply(0); return true;
                    case 119: slider->apply(255); return true;
                    default: return false;
                }
            };
            [picker addSubview:slider];
            [slider release];
        }
        for (std::size_t i = 0; i < fields.size(); ++i) {
            PropertyNumberInput::Actions actions;
            actions.submit = [this,i](auto text,int delta){if(!detaching)commitText(i,text,delta);};
            actions.returnPressed = [this]{focus(picker);};
            actions.cancel = [this]{focus(picker);};
            actions.tab = [this,i](bool backwards){
                if (backwards && i == 0) focus(picker);
                else if (!backwards && i + 1 == fields.size()) focus(add);
                else fields[backwards ? i-1 : i+1]->focus();
            };
            fields[i] = std::make_unique<PropertyNumberInput>(i == 0 ? "Hex color" : std::string(channelNames[i-1])+" hex",
                i == 0 ? 6 : 2,std::move(actions),"0123456789ABCDEFabcdef",12,sequence::Point{0,i == 0 ? 1.0f : 0.0f});
            fields[i]->setCentered();
        }
        if (const auto item=std::ranges::find(basicColours,rgb); item!=basicColours.end())
            basic.select(static_cast<int>(item-basicColours.begin()));
        else if (const auto slot=std::ranges::find(colours,rgb); slot!=colours.end())
            custom.select(static_cast<int>(slot-colours.begin()));
        setColour(rgb);
    }

    ~Impl() {
        window.close();
        [root removeFromSuperview];
        [picker release];
        [root release];
    }

    static void focus(NSView* view) { [view.window makeFirstResponder:view]; }

    void addCaption(Rect bounds,NSString* text) {
        auto* caption = [[ProducerNoteColourCaption alloc] initWithFrame:toolbarRect(bounds)];
        caption->text = text;
        [root addSubview:caption];
        [caption release];
    }

    void setButton(ProducerClassicExactButton* button,NSString* name,Rect bounds,std::function<void()> action) {
        configureButton(button);
        button.title = name;
        button.frame = toolbarRect(bounds);
        button->activate = std::move(action);
        button->redraw = [this]{form.invalidate(formBounds());};
        [root addSubview:button];
        [button release];
    }

    Rect formBounds() const {
        return {0,0,static_cast<float>(expanded ? expandedWidth : NativeNoteColourWindow::width),NativeNoteColourWindow::height};
    }

    bool attach(NSView* anchor) {
        root.frame = toolbarRect(formBounds());
        [anchor addSubview:root];
        form.attach(root,formBounds());
        if (custom.selected() >= 0) custom.focus();
        else basic.focus();
        keys = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown handler:^NSEvent*(NSEvent* event) {
            auto* target = event.window ? event.window : NSApp.keyWindow;
            if (target != root.window || std::ranges::any_of(fields,[](const auto& field){return field->focused();}))
                return event;
            constexpr auto modifiers=NSEventModifierFlagCommand|NSEventModifierFlagControl|NSEventModifierFlagOption;
            if (!(event.modifierFlags & modifiers) && event.keyCode == 53) {
                window.finish(0);
                return nil;
            }
            if (!(event.modifierFlags & modifiers) && (event.keyCode == 36 || event.keyCode == 76)) {
                if (root.window.firstResponder == cancel) window.finish(0);
                else accept();
                return nil;
            }
            if (expanded && event.keyCode == 48 && root.window.firstResponder == picker &&
                !(event.modifierFlags & modifiers)) {
                if (event.modifierFlags & NSEventModifierFlagShift) focus(custom.view());
                else fields.front()->focus();
                return nil;
            }
            return event;
        }];
        return true;
    }

    void detach() {
        if (keys) [NSEvent removeMonitor:std::exchange(keys,nil)];
        detaching = true;
        for (auto& field:fields) field->detach();
        detaching = false;
        spectrumSurface.detach();
        form.detach();
        [root removeFromSuperview];
    }

    void expand() {
        expanded = true;
        define.enabled = NO;
        auto* panel = root.window;
        auto bounds = [panel contentRectForFrameRect:panel.frame];
        bounds.size.width = expandedWidth;
        auto frame = [panel frameRectForContentRect:bounds];
        auto* screen = panel.screen;
        if (!screen) screen = NSScreen.mainScreen;
        const auto visible = screen.visibleFrame;
        frame.origin.x = std::clamp(NSMinX(frame),NSMinX(visible),std::max(NSMinX(visible),NSMaxX(visible)-NSWidth(frame)));
        [panel setFrame:frame display:YES];
        root.frame = toolbarRect(formBounds());
        picker.hidden = add.hidden = NO;
        form.attach(root,formBounds());
        spectrumSurface.attach(picker,{0,0,pickerFrame.width,pickerFrame.height});
        const Rect clip{0,0,pickerFrame.width,pickerFrame.height};
        fields.front()->attach(picker,{86,5,69,28},clip);
        for (std::size_t i=0; i<sliders.size(); ++i) {
            const auto b=channelField(i);
            fields[i+1]->attach(picker,{b.x+1,b.y+1,b.width-2,b.height-2},clip);
        }
        focus(picker);
    }

    void accept() {
        commit();
        window.finish(1);
    }
    void commit() {
        for(auto& field:fields)if(field->focused())field->commit();
    }
    void addColour() {
        commit();
        const auto index=static_cast<std::size_t>(std::max(0,custom.selected()));
        colours[index]=rgb;
        custom.refresh(index);
        basic.select(-1);
        custom.select(static_cast<int>(index));
        custom.focus();
    }
    void setColour(std::uint32_t colour) {
        rgb = colour;
        const auto r=float(component(rgb,0)), g=float(component(rgb,1)), b=float(component(rgb,2));
        const auto largest=std::max({r,g,b}), smallest=std::min({r,g,b});
        const auto chroma=largest-smallest;
        brightness=largest/255;
        saturation=largest==0?0:chroma/largest;
        hue=0;
        if(chroma>0){
            if(largest==r)hue=(g-b)/chroma;
            else if(largest==g)hue=2+(b-r)/chroma;
            else hue=4+(r-g)/chroma;
            hue/=6;
            if(hue<0)hue+=1;
        }
        refreshFields();
    }
    void setChannel(std::size_t i,int next) {
        const auto offset=(2-i)*8;
        const auto value=static_cast<std::uint32_t>(std::clamp(next,0,255));
        const auto nextColour=(rgb & ~(255u<<offset)) | (value<<offset);
        if(nextColour!=rgb)basic.select(-1);
        setColour(nextColour);
    }
    void commitText(std::size_t i,const std::string& text,int delta) {
        unsigned value=0;
        const auto* end=text.data()+text.size();
        const auto result=std::from_chars(text.data(),end,value,16);
        if(result.ec==std::errc{}&&result.ptr==end){
            if(i==0){
                if(value!=rgb)basic.select(-1);
                setColour(value);
            }else setChannel(i-1,static_cast<int>(value)+delta);
        }else refreshFields();
    }
    void movePicker(NSPoint point,bool started) {
        if(started){
            if(NSPointInRect(point,toolbarRect(spectrumHit)))drag=Drag::spectrum;
            else if(NSPointInRect(point,toolbarRect(hueHit)))drag=Drag::hue;
            else return;
            commit();
            focus(picker);
        }
        if(drag==Drag::none)return;
        const auto fraction=[](double n){ return static_cast<float>(std::clamp(n,0.0,1.0)); };
        if(drag==Drag::hue)hue=fraction((point.y-hueStrip.y)/hueStrip.height);
        else{
            saturation=fraction((point.x-spectrum.x)/spectrum.width);
            brightness=1-fraction((point.y-spectrum.y)/spectrum.height);
        }
        const auto colour=rgbFromPicker(hue,saturation,brightness);
        if(colour!=rgb)basic.select(-1);
        rgb=colour;
        refreshFields();
    }
    void refreshFields() {
        fields.front()->update(hex(rgb,6),true,false);
        const auto r=double(component(rgb,0)), g=double(component(rgb,1)), b=double(component(rgb,2));
        const auto luminance=0.241*r*r+0.691*g*g+0.068*b*b;
        fields.front()->setTextColour(luminance<127.5*127.5?0xffffffff:0xff000000);
        for(std::size_t i=0;i<sliders.size();++i){
            sliders[i]->value=static_cast<int>(component(rgb,i));
            fields[i+1]->update(hex(component(rgb,i),2),true,false);
        }
        spectrumSurface.invalidate({0,0,pickerFrame.width,pickerFrame.height});
    }

    void paintForm(sequence::Painter& painter) const {
        painter.fill(formBounds(),0xffefefef);
        painter.text(basicCaption,"Basic colors:",sequence::Font::caption,11,0xff000000);
        painter.text(customCaption,"Custom colors:",sequence::Font::caption,11,0xff000000);
        basic.paint(painter);
        custom.paint(painter);
        for(auto* button:{define,ok,cancel,add}){
            if(button.hidden)continue;
            const bool isCancel = root.window.firstResponder == cancel;
            const bool preferred = (button==ok&&!isCancel)||(button==cancel&&isCancel);
            paintClassicButton(painter,toolbarRegion(button.frame),{button.title.UTF8String,11,
                button.enabled==YES,false,button->pressed==YES,preferred,root.window.firstResponder==button});
        }
    }

    void paintPicker(sequence::Painter& painter) const {
        painter.fill({0,0,pickerFrame.width,pickerFrame.height},0xffefefef);
        painter.fill({4,4,233,30},0xff000000|rgb);
        painter.horizontalGradient(spectrum,0xffffffff,0xff000000|rgbFromPicker(hue,1,1));
        painter.verticalGradient(spectrum,0x00000000,0xff000000);
        constexpr std::array hueColours{0xffff0000u,0xffffff00u,0xff00ff00u,0xff00ffffu,0xff0000ffu,0xffff00ffu,0xffff0000u};
        for(std::size_t i=0;i+1<hueColours.size();++i){
            const auto top=std::round(float(i)*hueStrip.height/6);
            const auto bottom=std::round(float(i+1)*hueStrip.height/6);
            painter.verticalGradient({hueStrip.x,hueStrip.y+top,hueStrip.width,bottom-top},hueColours[i],hueColours[i+1]);
        }
        const auto x=std::round(spectrum.x+saturation*spectrum.width);
        const auto y=std::round(spectrum.y+(1-brightness)*spectrum.height);
        ring(painter,x,y,6,0xff1a1a1a);
        ring(painter,x,y,5,0xffe6e6e6);
        const auto marker=std::round(hueStrip.y+hue*hueStrip.height);
        const sequence::Point left[]{{206,marker-6},{214.6f,marker},{206,marker+6},{206,marker-6}};
        const sequence::Point right[]{{236,marker-6},{227.4f,marker},{236,marker+6},{236,marker-6}};
        for(const auto& arrow:{std::span<const sequence::Point>(left),std::span<const sequence::Point>(right)}){
            painter.fillPolygon(arrow,0xbfffffff);
            painter.stroke(arrow,1.2f,0xbf000000);
        }
        for(std::size_t i=0;i<sliders.size();++i){
            const auto entry=channelField(i);
            painter.text({0,entry.y,40,entry.height},std::string(channelNames[i])+":",sequence::Font::caption,11,0xff000000,
                sequence::TextAlignment::right);
            painter.fill(entry,0xffffffff);
            painter.outline(entry,0xffa5a5a5);
            const auto track=channelTrack(i);
            const auto centre=std::floor(track.y+track.height/2);
            const auto thumb=track.x+std::round(trackInset+(track.width-2*trackInset)*component(rgb,i)/255.0f)-3;
            painter.fill({track.x+3,centre,track.width-6,1},0xff909090);
            painter.fill({track.x+3,centre+1,track.width-6,1},0xffffffff);
            painter.fill({thumb,centre-7,6,15},0xffe8e8e8);
            painter.fill({thumb,centre-7,6,1},0xffffffff);
            painter.fill({thumb,centre-7,1,15},0xffffffff);
            painter.fill({thumb+5,centre-7,1,15},0xff808080);
            painter.fill({thumb,centre+7,6,1},0xff808080);
            if(root.window.firstResponder==sliders[i])painter.outline(track,0xffa5a5a5);
        }
    }
};

NativeNoteColourWindow::NativeNoteColourWindow(std::uint32_t rgb,Swatches& colours)
    : impl_(std::make_unique<Impl>(rgb,colours)) {}
NativeNoteColourWindow::~NativeNoteColourWindow() = default;
bool NativeNoteColourWindow::show(void* owner,Rect placement,Finished finished) {
    auto* view=impl_.get();
    return view->window.show(owner,"Color",width,height,
        [view](void* host){return view->attach(static_cast<NSView*>(host));},
        [view]{view->detach();},[view,finished=std::move(finished)](int result){
            if(finished)finished(result==1?std::optional(view->rgb):std::nullopt);
        },AppKitModalCaption::system,placement);
}
bool NativeNoteColourWindow::snapshot(const char* path) const {
    return impl_->window.visible() && snapshotClassicDialogView(impl_->root,path);
}

}
