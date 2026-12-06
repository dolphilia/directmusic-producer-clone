#pragma once

#include "NativeToolbarChoice.h"

#include <algorithm>
#include <array>
#include <cstdint>

namespace desktop {

class NativeSequenceToolbar {
public:
    static constexpr int width = 392, minimumWidth = 176;

    template<class Place>
    static int layout(int available, Place place) {
        constexpr int spacing = 2, rowHeight = 30, controlHeight = 19, snapWidth = 88;
        constexpr std::array widths{minimumWidth, snapWidth, width - minimumWidth - snapWidth - 2 * spacing};
        int x = 0, y = 0;
        for (std::size_t i = 0; i < widths.size(); ++i) {
            const int fieldWidth = std::min(widths[i], available);
            if (x > 0 && x + fieldWidth > available) {
                x = 0;
                y += rowHeight;
            }
            place(i, x, y + (rowHeight - controlHeight) / 2, fieldWidth, controlHeight);
            x += fieldWidth + spacing;
        }
        return y + rowHeight;
    }

    struct Actions {
        std::function<void(int)> choosePart, chooseSnap;
        std::function<void(std::string)> chooseChannel;
        std::function<void()> focusEditor;
        std::function<bool(NativeToolbarChoice::Key)> key;
    };

    NativeSequenceToolbar();
    ~NativeSequenceToolbar();
    void connect(Actions, std::string partTitle, std::string partTip, std::string snapTitle, std::string channelTip);
    void attach(void* host, sequence::Rect frame, sequence::Rect clip, bool floating);
    void setParts(std::vector<NativeToolbarChoice::Item>);
    void setSnapChoices(std::vector<NativeToolbarChoice::Item>);
    void setPart(int);
    void setSnap(int);
    int snap() const;
    void setChannel(std::uint32_t oneBasedChannel);
    bool displayed() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
