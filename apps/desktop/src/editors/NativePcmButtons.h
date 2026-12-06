#pragma once

#include "../appearance/AppKitControlButtons.h"
#include "../appearance/NativeApplicationCommands.h"

#include <array>

namespace desktop {

class NativePcmButtons final : private NativeApplicationCommands::Listener {
public:
    NativePcmButtons(std::function<void(sequence::Rect)> redrawButton, std::function<void()> refreshLayout);
    ~NativePcmButtons() override;

    void bind(NativeApplicationCommands&);
    void layout(sequence::Point origin, bool visible);
    void place(void* host, sequence::Rect frame, sequence::Rect clip);
    void paint(sequence::Painter&) const;
    std::array<void*, 4> keyViews() const;

private:
    void commandStatusChanged() override;

    juce::WeakReference<NativeApplicationCommands> commands_;
    const std::function<void()> refreshLayout_;
    std::array<sequence::Rect, 4> bounds_{};
    std::array<bool, 4> enabled_{}, attached_{};
    bool visible_ = false;
    AppKitControlButtons buttons_;
};

}
