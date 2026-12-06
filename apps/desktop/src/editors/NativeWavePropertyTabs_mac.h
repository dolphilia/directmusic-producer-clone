#pragma once

#include "NativeWavePropertyTabs.h"

#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/PropertyFrame.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <numeric>
#include <utility>

namespace desktop {

class WavePropertyTabStrip {
public:
    WavePropertyTabStrip(NSView* root, NativeWavePropertyTabs headings, std::function<void(std::size_t, bool)> open,
                         const std::function<void()>& redraw)
        : headings_(std::move(headings)), open_(std::move(open)) {
        for (std::size_t i = 0; i < headings_.count; ++i) {
            auto* tab = [ProducerClassicExactButton new];
            tab.title = [NSString stringWithUTF8String:headings_.titles[i].c_str()];
            tab.buttonType = NSButtonTypeMomentaryPushIn;
            tab.focusRingType = NSFocusRingTypeNone;
            tab.target = tab;
            tab.action = @selector(invoke:);
            tab->activate = [this, i] { select(i, false); };
            tab->redraw = redraw;
            [root addSubview:tab];
            [tab release];
            tabs_[i] = tab;
        }
        active().state = NSControlStateValueOn;
        [active() setAccessibilitySelected:YES];
    }

    ProducerClassicExactButton* active() const { return tabs_[headings_.selected]; }

    void layout(float width) {
        const auto total = std::accumulate(headings_.widths.begin(), headings_.widths.end(), 0.0f);
        const auto ratio = total > 0 ? std::min(1.0f, (width - 14) / total) : 1.0f;
        float x = 7;
        for (std::size_t i = 0; i < headings_.count; ++i) {
            const auto tabWidth = std::round(headings_.widths[i] * ratio);
            frames_[i] = {x, static_cast<float>(headings_.top), tabWidth, 23};
            tabs_[i].frame = nativeFrame(frames_[i]);
            x += tabWidth;
        }
    }

    void move(bool left) {
        const auto target = static_cast<int>(headings_.selected) + (left ? -1 : 1);
        if (target >= 0 && static_cast<std::size_t>(target) < headings_.count)
            select(static_cast<std::size_t>(target), true);
    }

    void paint(sequence::Painter& painter, sequence::Rect bounds) const {
        const auto pageTop = static_cast<float>(headings_.top + 23);
        paintPropertyPage(painter, {7, pageTop, bounds.width - 14, bounds.height - pageTop - 4});
        painter.fill({7, pageTop - 1, bounds.width - 14, 1}, 0xffffffff);
        for (std::size_t i = 0; i < headings_.count; ++i) {
            const auto& caption = headings_.titles[i];
            auto* tab = tabs_[i];
            paintPropertyTab(painter, frames_[i], {caption, classicDialogCaptionHeight(caption, 12, propertyTabJapaneseHeight),
                static_cast<float>(headings_.captionInset), i == headings_.selected, true, tab->pressed == YES,
                tab.window.firstResponder == tab, false});
        }
    }

private:
    static NSRect nativeFrame(sequence::Rect area) { return NSMakeRect(area.x, area.y, area.width, area.height); }

    void select(std::size_t i, bool keepFocus) {
        if (i == headings_.selected) [active().window makeFirstResponder:active()];
        else if (auto open = open_) open(i, keepFocus);
    }

    NativeWavePropertyTabs headings_;
    std::function<void(std::size_t, bool)> open_;
    std::array<ProducerClassicExactButton*, NativeWavePropertyTabs::capacity> tabs_{};
    std::array<sequence::Rect, NativeWavePropertyTabs::capacity> frames_{};
};

}
