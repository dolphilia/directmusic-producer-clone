#pragma once

#include <producer/engine/audio_player.h>
#include <producer/formats/riff.h>
#include <juce_gui_extra/juce_gui_extra.h>

namespace desktop {
class PluginInstruments {
public:
    using ExportReady=std::function<void(std::shared_ptr<producer::engine::InstrumentRack>,std::string)>;
    PluginInstruments(juce::Component& owner,producer::engine::AudioPlayer&,std::function<bool()> canEdit,
        std::function<void(producer::formats::Bytes)> save,std::function<void(std::string)> report);
    ~PluginInstruments();
    void show();
    void restore(producer::formats::ByteView);
    void store();
    void poll();
    void prepareExport(double sampleRate,ExportReady);
    bool ready() const noexcept;
private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};
}
