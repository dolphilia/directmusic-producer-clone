#pragma once
#include "../playback/HalionPresetCatalog.h"

#include <producer/engine/audio_player.h>
#include <producer/formats/riff.h>
#include <producer/formats/band.h>
#include <juce_core/juce_core.h>
#include <map>

namespace producer::formats::directmusic { struct SegmentView; }

namespace desktop {
class PluginInstruments {
public:
    using ExportReady=std::function<void(std::shared_ptr<producer::engine::InstrumentRack>,std::string)>;
    PluginInstruments(void* owner,producer::engine::AudioPlayer&,std::function<bool()> canEdit,
        std::function<void(producer::formats::Bytes)> save,std::function<void(std::string)> report,
        std::function<void()> defaultEditorChanged);
    ~PluginInstruments();
    void show();
    void restore(producer::formats::ByteView,std::optional<HalionProduct> defaultProduct={});
    void selectDefault(std::optional<HalionProduct>,bool projectOpen,std::function<bool()> commit);
    std::optional<HalionProduct> defaultHalion() const noexcept;
    bool defaultEditorVisible() const;
    bool canToggleDefaultEditor() const;
    bool toggleDefaultEditor();
    std::uint64_t rackRevision() const noexcept;
    bool canChooseHalionProgram(std::uint32_t pchannel) const;
    bool prepareBandPrograms(const producer::formats::directmusic::SegmentView&,
                             const producer::music::TempoMap&,double startSeconds,std::string scoreKey,
                             std::function<void(std::string)> complete);
    std::string defaultError() const;
    const std::string& bandNotice() const noexcept;
    void store();
    void poll();
    void prepareExport(double sampleRate,ExportReady,producer::formats::directmusic::SegmentView,
                       producer::music::TempoMap,producer::music::Tick at,std::string scoreKey);
    std::map<std::uint8_t,juce::String> gmSounds(std::uint32_t pchannel) const;
    int primeGmSounds(std::span<const producer::formats::directmusic::BandEvent>,producer::music::Tick);
    bool ready() const noexcept;
    bool snapshotAssignment(const juce::File&) const;
    bool snapshotParameters(const juce::File&) const;
private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};
}
