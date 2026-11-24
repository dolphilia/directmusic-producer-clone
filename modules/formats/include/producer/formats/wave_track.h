#pragma once
#include <producer/formats/directmusic.h>
#include <producer/music/variation.h>
#include <span>
#include <utility>
namespace producer::formats::directmusic {
inline constexpr std::uint32_t waveTrackClass=0xeed36461;
inline constexpr std::uint32_t waveTrackSyncVariations=1,waveTrackPersistControl=2;
inline constexpr std::uint32_t waveItemStreaming=0x02,waveItemNoInvalidate=0x04,waveItemIgnoreLoops=0x20;
inline constexpr std::uint32_t waveVariationModeMask=15;
inline constexpr std::uint32_t waveLayerLimit=1024;
using WaveVariationMode=music::VariationMode;
struct WaveVariationSettings {std::uint32_t lock=0,mode=0;};
struct WavePartView {
    std::optional<std::uint32_t> visibleVariations;
    std::optional<bool> expanded;
    std::optional<int> layerHeight;
};
struct WaveAddress {std::size_t track=0,part=0,item=0;bool operator==(const WaveAddress&) const=default;};
struct WavePartAddress {std::size_t track=0,part=0;bool operator==(const WavePartAddress&) const=default;};
struct WavePartVisibility {WavePartAddress part;std::uint32_t mask;bool expanded;};
struct WavePartSettings {
    std::uint32_t pchannel=0,variations=UINT32_MAX;
    std::int32_t volume=0;
};
struct WavePart {
    WavePartAddress address;
    WavePartSettings settings;
    std::uint32_t index=0;
    std::size_t eventCount=0;
    bool clockTime=false;
    bool canDelete=false;
    WaveVariationSettings variation;
    std::uint32_t trackFlags=0;
    std::uint32_t layers=1;
    WavePartView view;
    std::string name;
};
std::int32_t waveTrackAttenuation(const Chunk&,std::size_t track);
void setWaveTrackAttenuation(Chunk&,std::size_t track,std::int32_t attenuation);
void setWavePartName(Chunk&,WavePartAddress,const std::string&);
void setWavePartVisibleVariations(Chunk&,WavePartVisibility);
struct WavePlacement {
    // time/duration: 100 ns for clock-time parts, 768 PPQ for music-time parts.
    // offset: always 100 ns. Pitch: cents. Volume: hundredths of dB.
    std::int64_t time=0,offset=0,duration=1;
    std::int32_t volume=0,pitch=0;
};
struct WaveRandomization {std::uint16_t volume=0,pitch=0;}; // 0.01 dB and cents
struct WaveLoopRange {
    std::uint32_t start=0,end=0; // inclusive end
    bool operator==(const WaveLoopRange&) const = default;
};
struct WaveItem {
    WaveAddress address;
    WavePlacement placement;
    std::uint32_t pchannel=0,variations=1,partVariations=1;
    std::uint32_t loopStart=0,loopEnd=0; // inclusive end; 0/0 disables
    std::optional<WaveLoopRange> designLoop;
    std::int32_t partVolume=0,trackVolume=0;
    std::uint32_t flags=0,trackFlags=0,partFlags=0,lockToPart=0;
    std::uint32_t partIndex=0;
    std::uint16_t volumeRange=0,pitchRange=0;
    bool clockTime=true;
    CollectionReference reference;
    std::uint32_t groups=1;
    std::uint32_t layer=0;
    std::int32_t logicalTime=0;
    bool hasSource() const {return reference.identity.has_value()||!reference.filename.empty();}
};
Guid waveTrackIdentity();
std::vector<WaveItem> inspectWaveItems(const Chunk& segment);
std::vector<WavePart> inspectWaveParts(const Chunk& segment);
std::size_t addWaveTrack(Chunk& segment,bool clockTime=true,std::uint32_t pchannel=0,std::uint32_t groups=1);
WavePartAddress addWavePart(Chunk& segment,std::size_t track,WavePartSettings={});
void changeWavePart(Chunk& segment,WavePartAddress,WavePartSettings,std::optional<WaveVariationSettings> variation={});
void setWaveTrackPersistControl(Chunk& segment,std::size_t track,bool enabled);
void setWaveTrackSyncVariations(Chunk& segment,std::size_t track,bool enabled);
void deleteEmptyWavePart(Chunk& segment,WavePartAddress);
void insertWaveLayer(Chunk& segment,WavePartAddress,std::uint32_t before);
void setWaveItemLayer(Chunk& segment,WaveAddress,std::uint32_t layer);
std::size_t insertWaveItem(Chunk& segment,std::size_t track,std::size_t part,const Chunk& wave,const WavePlacement&,
                           std::uint32_t variations=1,std::optional<WaveLoopRange> loop={},
                           std::optional<std::int32_t> logicalTime={});
std::size_t insertEmptyWaveItem(Chunk& segment,WavePartAddress,music::Tick tick,std::uint32_t variations);
void assignWaveItemSource(Chunk& segment,WaveAddress,const Chunk& wave);
std::optional<WaveLoopRange> waveSourceLoop(const Chunk& wave);
void setWaveItemDesignLoop(Chunk& segment,WaveAddress,WaveLoopRange);
void setWaveItemVariations(Chunk& segment,WaveAddress,std::uint32_t enabled);
void mergeWaveVariations(Chunk& segment,WavePartAddress,std::uint32_t active);
void changeWaveItem(Chunk& segment,WaveAddress,const WavePlacement&,std::uint32_t loopStart,std::uint32_t loopEnd,
                    std::optional<std::uint32_t> variations={},std::optional<WaveRandomization> randomization={},
                    std::optional<std::int32_t> logicalTime={});
void setWaveItemInvalidation(Chunk& segment,WaveAddress,bool ignoreLoops,bool noInvalidate);
void setWaveItemStreaming(Chunk& segment,WaveAddress,bool enabled);
void deleteWaveItem(Chunk& segment,WaveAddress);
void deleteWaveItems(Chunk& segment,std::span<const WaveAddress>);
std::pair<music::Tick,music::Tick> waveTimelineSpan(const WaveItem&,const music::TempoMap&);
std::pair<music::Tick,music::Tick> waveDisplaySpan(const WaveItem&,const music::TempoMap&);
// Keep the logical beat offset when moving a Music Time Wave item.
std::int32_t waveLogicalTimeAfterMove(const WaveItem&,const music::MeterMap&,music::Tick start);
WavePlacement wavePlacementAt(const WaveItem&,const music::TempoMap&,music::Tick anchor,
                              bool resizeEnd,bool preserveSubTick);
// Updates only placement time/duration and, when needed, Segment length.
void placeWaveOnTimeline(Chunk& segment,WaveAddress,std::int64_t time,std::int64_t duration);
struct WavePosition {
    WaveAddress address;
    std::int64_t time,duration;
    std::optional<std::int32_t> logicalTime={};
};
void placeWavesOnTimeline(Chunk& segment,std::span<const WavePosition>);
WaveAddress moveWaveToPart(Chunk& segment,WaveAddress source,WavePartAddress destination,std::uint32_t layer,
                           const WavePlacement&,std::optional<std::int32_t> logicalTime={});

class WaveClipboard {
public:
    const CollectionReference& reference() const noexcept {return reference_;}
private:
    friend std::vector<WaveClipboard> copyWaveItems(const Chunk&,std::span<const WaveAddress>);
    friend std::vector<WaveAddress> pasteWaveItems(Chunk&,WavePartAddress,std::span<const WaveClipboard>,music::Tick);
    Chunk event_, part_, track_;
    bool clockTime_=false;
    CollectionReference reference_;
};
WaveClipboard copyWaveItem(const Chunk& segment,WaveAddress);
std::vector<WaveClipboard> copyWaveItems(const Chunk& segment,std::span<const WaveAddress>);
WaveAddress pasteWaveItem(Chunk& segment,WavePartAddress,const WaveClipboard&,music::Tick cursor);
std::vector<WaveAddress> pasteWaveItems(Chunk& segment,WavePartAddress,std::span<const WaveClipboard>,music::Tick cursor);
}
