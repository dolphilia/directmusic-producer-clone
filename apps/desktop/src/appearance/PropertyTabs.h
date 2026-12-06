#pragma once

#include "PropertyTabMetrics.h"

#include <functional>
#include <vector>

namespace desktop {

class PropertyTabs {
public:
    void setSegmentStyle(bool enabled) { style_ = enabled ? PropertyTabStyle::segment : PropertyTabStyle::general; }
    void setMotifStyle() { style_ = PropertyTabStyle::motif; }
    bool usesSegmentStyle() const { return style_ == PropertyTabStyle::segment; }
    bool usesArrowNavigation() const { return style_ != PropertyTabStyle::general; }
    void setVisible(bool visible) { visible_ = visible; }
    bool isVisible() const { return visible_; }

    void add(const juce::String& source);
    void clearTabs();
    void select(int index);
    int getCurrentTabIndex() const { return current_; }
    juce::String tabCaption(int index) const;
    int preferredTabWidth(int index) const;
    std::function<void(int, bool)> onChange;

private:
    std::vector<juce::String> captions_;
    PropertyTabStyle style_ = PropertyTabStyle::general;
    int current_ = -1;
    bool visible_ = true;
};

}
