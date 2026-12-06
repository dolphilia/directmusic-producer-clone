#pragma once

#include "TimelineControlState.h"
#include "../appearance/AppKitEditorPointer.h"
#include "../appearance/PartControlPaint.h"

class TimelineDisclosureButton final : public TimelineButtonState {
public:
    explicit TimelineDisclosureButton(const char* title = "Sequence Part") { setTitle(title); }
    using Reference = juce::WeakReference<TimelineDisclosureButton>;

    void setWantsKeyboardFocus(bool focusable) { focusable_ = focusable; }
    void setMouseClickGrabsKeyboardFocus(bool focusOnPress) { focusOnPress_ = focusOnPress; }
    bool inputHasFocus() const { return input_ && input_->focused(); }
    void focusNativeInput() const { if (input_) input_->focus(); }

    void placeNativeInput(void* host, desktop::sequence::Rect frame, desktop::sequence::Rect clip) {
        if (!host || !isVisible() || clip.empty()) {
            if (input_) input_->detach();
            return;
        }
        if (!input_) {
            input_=std::make_unique<desktop::AppKitEditorPointer>("","",desktop::AppKitEditorPointer::Actions{
                .press=[this](auto event) {
                    if (event.contextMenu) return false;
                    armed_=true;
                    if (const auto action=nativeMouseDown) action();
                    return true;
                },
                .drag=[this](auto event) {
                    const bool inside=clip_.contains(event.local);
                    if (std::exchange(armed_,inside)!=inside) invalidate();
                },
                .release=[this](auto event) { if (clip_.contains(event.local)) activate(); },
                .activate=[this] { return activate(); },
                .focusChanged=[this] { invalidate(); },
                .appearanceChanged=[this] { invalidate(); },
                .scrollAt=[this](auto point,float x,float y,bool shift) {
                    return nativeScroll&&nativeScroll(point,x,y,shift);
                }
            });
        }
        clip_=clip;
        input_->setButtonState(getTitle().toStdString(),getToggleState(),focusable_);
        input_->configureButton(isEnabled(),focusOnPress_,getDescription().toStdString());
        input_->attach(host,frame,clip);
    }

    void paintNativeFace(desktop::sequence::Painter& painter,desktop::sequence::Rect bounds) const {
        desktop::paintPartDisclosure(painter,bounds,getToggleState(),armed_&&input_&&input_->tracking(),inputHasFocus());
    }

    std::function<void()> nativeMouseDown;
    std::function<bool(desktop::sequence::Point,float,float,bool)> nativeScroll;

private:
    bool activate() const {
        const auto action=onClick;
        if (!isEnabled() || !action) return false;
        action();
        return true;
    }
    void invalidate() const { if (redraw) redraw(); }

    desktop::sequence::Rect clip_;
    std::unique_ptr<desktop::AppKitEditorPointer> input_;
    bool armed_=false, focusable_=true, focusOnPress_=false;
    JUCE_DECLARE_WEAK_REFERENCEABLE(TimelineDisclosureButton)
};
