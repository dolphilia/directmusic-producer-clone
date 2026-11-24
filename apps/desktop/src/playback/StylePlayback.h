#pragma once

#include "PlaybackSources.h"
#include <producer/engine/renderer.h>
#include <producer/formats/style.h>
#include <producer/music/variation.h>
#include <map>

namespace desktop {
struct StylePreviewOptions {
    unsigned variation=0; // 0 uses the PartRef selection modes.
    std::optional<producer::formats::directmusic::BandAddress> band;
    bool loopPattern=false;
    std::optional<double> tempo;
    producer::music::HarmonyTimeline harmony;
    producer::music::Tick harmonyOrigin=0;
    std::optional<producer::music::Tick> variationOrigin;
    std::optional<producer::music::Tick> durationLimit;
    std::optional<producer::music::Tick> enterTime;
    bool sharedEntryChord=false;
    bool filterChordVariations=false;
    bool followPerformanceHarmony=false;
    bool embeddedPattern=false;
    bool respectChordInversions=false;
    std::uint32_t groups=1;
    bool auditionPatternDisplays=false;
    std::span<const std::uint32_t> orderedPatternChoices;
    std::span<const std::uint32_t> patternLoopMasks;
    bool holdPatternAudition=false;
    bool auditionPartFocused=true;
    bool includePartPickups=false,includePartTail=false;
};

bool usesPatternAuditionOrder(std::uint8_t mode);

struct PartVariationChange {
    producer::music::Tick time;
    std::uint32_t mask;
};
bool hasChordVariationCriteria(const producer::formats::directmusic::StylePart&);
std::uint32_t patternLoopMask(const producer::formats::directmusic::StylePart&,
    const producer::formats::directmusic::StylePartRef&);
std::uint32_t patternVariationAt(std::uint32_t initial,std::span<const PartVariationChange>,producer::music::Tick);

struct StylePreview {
    producer::engine::SegmentPlayback playback;
    producer::music::Tick start=0;
    std::string name;
    bool motif=false;
    std::vector<std::uint32_t> variations;
    std::vector<std::vector<PartVariationChange>> partVariationChanges;
    std::vector<producer::engine::LoopVariationEvent> loopNotes;
    std::vector<producer::music::ChannelVariation> channelVariations;
    std::vector<std::string> notices;
    std::vector<std::filesystem::path> externalFiles;
};
struct PreparedStylePhrase {
    StylePreview preview;
    producer::engine::StylePatternVariations selection;
};

class StyleVariationState {
public:
    explicit StyleVariationState(std::uint32_t seed=std::mt19937::default_seed):random_(seed){}
    void resetOrder() {history_.clear();}
    std::vector<std::uint32_t> advance(const producer::formats::directmusic::StyleView&,
        const producer::formats::directmusic::StylePattern&,const StylePreviewOptions&,std::vector<std::string>& notices,
        std::span<producer::music::VariationHistory> patternAuditionOrder={});
    std::uint32_t chooseAtSwitch(unsigned mode,std::uint32_t candidates,producer::music::VariationHistory&);
private:
    struct History {
        std::uint32_t mask;
        producer::music::VariationMode mode;
        producer::music::VariationHistory selection;
    };
    std::map<std::pair<unsigned,std::size_t>,History> history_;
    std::mt19937 random_;
};

StylePreview previewStylePattern(const producer::project::Document&,std::size_t pattern,
    PlaybackCatalog,const StylePreviewOptions&,StyleVariationState&,
    const producer::formats::directmusic::DlsQueries* queries=nullptr);
StylePreview previewStylePattern(const producer::project::DocumentSnapshot&,std::size_t pattern,
    PlaybackCatalog,const StylePreviewOptions&,StyleVariationState&,const ScopedLookup& = {},
    const producer::formats::directmusic::DlsQueries* queries=nullptr);
StylePreview previewStylePattern(const producer::project::DocumentSnapshot&,const producer::formats::directmusic::StyleView&,
    std::size_t pattern,PlaybackCatalog,const StylePreviewOptions&,StyleVariationState&,const ScopedLookup& = {},
    const producer::formats::directmusic::DlsQueries* queries=nullptr);
StylePreview stylePhrase(const producer::formats::directmusic::StyleView&,std::size_t pattern,
    const StylePreviewOptions&,StyleVariationState&,std::span<std::uint32_t> patternChoices={},
    std::span<producer::music::VariationHistory> patternAuditionOrder={});
PreparedStylePhrase prepareStylePhrase(const producer::formats::directmusic::StyleView&,std::size_t pattern,
    const StylePreviewOptions&);
std::optional<producer::formats::directmusic::BandEvent> defaultStyleBand(const producer::formats::Chunk&,
    std::uint32_t groups);
void applyStyleBand(StylePreview&,producer::formats::directmusic::BandEvent,const std::filesystem::path&,
    PlaybackCatalog,const ScopedLookup&,const producer::formats::directmusic::DlsQueries* queries=nullptr);
producer::music::Tick styleHarmonyOrigin(const producer::formats::directmusic::SegmentView&,
    producer::music::Tick,producer::engine::LaunchBoundary,std::uint64_t loops);
producer::music::Tick styleHarmonyOrigin(const producer::engine::SegmentPlayback&,
    producer::music::Tick,producer::engine::LaunchBoundary,std::uint64_t loops);
}
