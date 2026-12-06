#pragma once

#include "../sequence/IntegerGeometry.h"
#include <juce_events/juce_events.h>
#include <functional>
#include <utility>

class TimelineControlState {
public:
    auto getBounds() const { return bounds_; }
    int getWidth() const { return bounds_.width; }
    int getHeight() const { return bounds_.height; }
    void setBounds(int x, int y, int width, int height) { bounds_ = {x, y, width, height}; }
    bool isVisible() const { return visible_; }
    void setVisible(bool visible) { visible_ = visible; }
    bool isEnabled() const { return enabled_; }
    void setEnabled(bool enabled) { enabled_ = enabled; }
    const juce::String& getTitle() const { return title_; }
    void setTitle(juce::String title) { title_ = std::move(title); }

private:
    desktop::sequence::IntRect bounds_;
    juce::String title_;
    bool visible_ = false, enabled_ = true;
};

class TimelineButtonState : public TimelineControlState {
public:
    explicit TimelineButtonState(juce::String caption = {}) : caption_(std::move(caption)) {}

    const juce::String& getButtonText() const { return caption_; }
    void setButtonText(juce::String caption) {
        if (caption_ == caption) return;
        caption_ = std::move(caption);
        repaint();
    }
    const juce::String& getTooltip() const { return tooltip_; }
    void setTooltip(juce::String tooltip) { tooltip_ = std::move(tooltip); }
    const juce::String& getDescription() const { return description_; }
    void setDescription(juce::String description) { description_ = std::move(description); }
    bool isToggleable() const { return toggleable_; }
    void setToggleable(bool toggleable) { toggleable_ = toggleable; }
    bool getToggleState() const { return selected_; }
    void setToggleState(bool selected, juce::NotificationType) {
        if (selected_ == selected) return;
        selected_ = selected;
        repaint();
    }

    void repaint() const { if (redraw) redraw(); }
    std::function<void()> onClick, redraw;

private:
    juce::String caption_, tooltip_, description_;
    bool toggleable_ = false, selected_ = false;
};
