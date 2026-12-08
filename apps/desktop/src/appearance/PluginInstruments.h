#pragma once
#include "../playback/HalionPresetCatalog.h"
#include "../playback/PluginOutputs.h"

#include <producer/engine/audio_player.h>
#include <producer/formats/riff.h>
#include <producer/formats/band.h>
#include <juce_core/juce_core.h>
#include <bitset>
#include <filesystem>
#include <map>
#include <set>

namespace producer::formats::directmusic { struct SegmentView; }

namespace desktop {
class HostedInstrument;
class PluginInstruments {
public:
    using ExportReady=std::function<void(std::shared_ptr<producer::engine::InstrumentRack>,std::string)>;
    struct AutomationSequencePart {
        std::uint32_t channel;
        std::string name;
        std::function<void(producer::formats::Bytes,std::uint8_t)> saveWithLane;
    };
    struct AutomationContext {
        std::set<std::pair<std::uint32_t,std::uint8_t>> usedControllers;
        std::optional<AutomationSequencePart> part;
        std::function<void(producer::music::InstrumentParameter)> addParameterLane;
    };
    PluginInstruments(void* owner,producer::engine::AudioPlayer&,std::function<bool()> canEdit,
        std::function<void(producer::formats::Bytes)> save,std::function<void(std::string)> report,
        std::function<void()> defaultEditorChanged,std::function<AutomationContext()> automationContext,
        std::function<std::bitset<16>()> sonicOccupiedChannels);
    ~PluginInstruments();
    void show();
    void restore(producer::formats::ByteView,std::optional<HalionProduct> defaultProduct={});
    void selectDefault(std::optional<HalionProduct>,bool projectOpen,std::function<bool()> commit);
    std::optional<HalionProduct> defaultHalion() const noexcept;
    std::shared_ptr<HostedInstrument> defaultHalionVoice() const;
    bool defaultEditorVisible() const;
    bool canToggleDefaultEditor() const;
    bool toggleDefaultEditor();
    bool canShowHalionAutomation() const;
    void showHalionAutomation(void* owner);
    bool canSetHalionOutputs() const;
    bool hasHalionExportOutputs() const;
    std::vector<PluginOutputRow> halionOutputs() const;
    std::string setHalionOutputs(std::uint64_t revision,std::vector<PluginOutputRoute>);
    std::uint64_t rackRevision() const noexcept;
    bool canChooseHalionProgram(std::uint32_t pchannel) const;
    using AuditionResult=std::function<void(bool,std::string)>;
    void auditionHalionProgram(std::uint32_t pchannel,std::bitset<16> usedChannels,
        const producer::formats::directmusic::SegmentView* primary,const std::filesystem::path& primaryProject,
        const producer::formats::directmusic::HalionProgramReference&,int gmNumber,AuditionResult);
    void stopHalionAudition(bool close=false);
    bool prepareBandPrograms(const producer::formats::directmusic::SegmentView&,
                             const producer::music::TempoMap&,double startSeconds,std::string scoreKey,
                             const std::filesystem::path& projectFile,
                             std::function<void(std::string)> complete);
    std::string defaultError() const;
    const std::string& bandNotice() const noexcept;
    void store();
    void poll();
    void prepareExport(double sampleRate,ExportReady,producer::formats::directmusic::SegmentView,
                       producer::music::TempoMap,std::string scoreKey,std::filesystem::path projectFile);
    std::map<std::uint8_t,juce::String> gmSounds(std::uint32_t pchannel) const;
    std::map<std::uint8_t,std::string> defaultHalionGmNames() const;
    struct GmSoundWait {int milliseconds=0;std::string sounds;};
    GmSoundWait primeGmSounds(std::span<const producer::formats::directmusic::BandEvent>,
        const producer::music::TempoMap&,double startSeconds);
    bool ready() const noexcept;
    bool snapshotAssignment(const juce::File&) const;
    bool snapshotParameters(const juce::File&) const;
private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};
}
