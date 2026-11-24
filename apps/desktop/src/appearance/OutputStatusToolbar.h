#pragma once

#include "ProducerLook.h"
#include <juce_gui_extra/juce_gui_extra.h>
#include <producer/engine/audio_player.h>
#include <map>

namespace desktop {

class OutputStatusToolbar final : public juce::Component {
public:
    OutputStatusToolbar(producer::engine::AudioPlayer&,juce::PropertiesFile&);
    ~OutputStatusToolbar() override;

    void update();
    int dockedWidth() const noexcept;
    int dockedHeight(int width) const noexcept;
    juce::String hoverStatus();
    void resized() override;
    void diagnostics(juce::DynamicObject&) const;
    juce::String channelName(std::uint32_t) const;
    std::function<void()> layoutChanged;
    std::function<void()> allNotesOff;
    std::function<void()> channelNameChanged;

private:
    void visibilityChanged() override;
    class ChannelButton;
    class AllNotesOffButton final : public ProducerToolbarButton {
    public:
        explicit AllNotesOffButton(OutputStatusToolbar&);
    private:
        void mouseDown(const juce::MouseEvent&) override;
        void mouseUp(const juce::MouseEvent&) override;
        bool keyPressed(const juce::KeyPress&) override;
        OutputStatusToolbar& owner_;
    };
    producer::engine::AudioPlayer& audio_;
    juce::PropertiesFile& settings_;
    std::vector<producer::engine::OutputChannelStatus> levels_;
    AllNotesOffButton allNotesOff_{*this};
    juce::Component strip_;
    juce::Viewport viewport_;
    std::map<std::uint32_t,std::unique_ptr<ChannelButton>> channels_;
    std::unique_ptr<juce::DialogWindow> renameDialog_;
    bool discardPeaks_=true;

    void clear();
    void rename(ChannelButton&);
};

}
