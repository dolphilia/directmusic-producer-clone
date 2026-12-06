#pragma once

#include <producer/engine/audio_player.h>
#include <producer/formats/riff.h>
#include <juce_core/juce_core.h>

namespace desktop {
class PluginInstruments {
public:
    using ExportReady=std::function<void(std::shared_ptr<producer::engine::InstrumentRack>,std::string)>;
    PluginInstruments(void* owner,producer::engine::AudioPlayer&,std::function<bool()> canEdit,
        std::function<void(producer::formats::Bytes)> save,std::function<void(std::string)> report);
    ~PluginInstruments();
    void show();
    void restore(producer::formats::ByteView);
    void store();
    void poll();
    void prepareExport(double sampleRate,ExportReady);
    bool ready() const noexcept;
    bool snapshotAssignment(const juce::File&) const;
    bool snapshotParameters(const juce::File&) const;
private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};
}
