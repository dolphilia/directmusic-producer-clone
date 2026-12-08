#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <producer/engine/audio_player.h>
#include <map>

#include "NativeOutputStatusControls.h"

namespace desktop {

class OutputChannelNameWindow;

class OutputStatusToolbar final
{
public:
    OutputStatusToolbar(producer::engine::AudioPlayer&,juce::PropertiesFile&);
    ~OutputStatusToolbar();

    void update();
    int dockedWidth() const noexcept;
    int dockedHeight(int width) const noexcept;
    juce::String hoverStatus();
    bool displayed() const;
    void attachNative(void*, sequence::Rect, sequence::Rect clip, bool insideHost);
    void diagnostics(juce::DynamicObject&) const;
    juce::String channelName(std::uint32_t) const;
    producer::engine::OutputChannelStatus channelStatus(std::uint32_t) const;
    std::function<void()> layoutChanged;
    std::function<void()> allNotesOff;
    std::function<void()> channelNameChanged;

private:
    producer::engine::AudioPlayer& audio_;
    juce::PropertiesFile& settings_;
    std::vector<producer::engine::OutputChannelStatus> levels_;
    struct ChannelStatus {
        juce::String name;
        producer::engine::OutputChannelStatus level;
    };
    NativeOutputStatusControls view_;
    std::map<std::uint32_t, ChannelStatus> channels_;
    std::unique_ptr<OutputChannelNameWindow> renameDialog_;
    bool discardPeaks_=true;

    void clear();
    void sendAllNotesOff();
    void rename(std::uint32_t);
    JUCE_DECLARE_WEAK_REFERENCEABLE(OutputStatusToolbar)
};

}
