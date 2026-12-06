#include "SegmentCreation.h"
#include "SequenceControllerChoices.h"
#include "../appearance/ProducerText.h"
#include "PatternLengthDialog.h"
#include "TimeSignatureDialog.h"
#include <producer/formats/style.h>
#include <producer/formats/wave_track.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace dm = producer::formats::directmusic;
namespace music = producer::music;
namespace desktop {
juce::String segmentClockText(std::uint64_t milliseconds) {
    return juce::String(formatSegmentClock(milliseconds));
}
namespace {


struct TrackChoice {
    const char* name;
    std::optional<dm::TrackType> type;
    bool wave = false;
};
constexpr TrackChoice trackChoices[]{
    {"Band Track", dm::TrackType::bands}, {"Chord Track", dm::TrackType::chords},
    {"Chordmap Track", dm::TrackType::chordMaps}, {"Groove Track", dm::TrackType::commands},
    {"Lyric Track", dm::TrackType::lyrics}, {"Marker Track", dm::TrackType::markers},
    {"Mute Track", dm::TrackType::mutes}, {"Parameter Control Track", dm::TrackType::parameters},
    {"Pattern Track", dm::TrackType::patterns}, {"Script Track", dm::TrackType::scripts},
    {"Segment Trigger Track", dm::TrackType::segmentRefs}, {"Sequence Track", dm::TrackType::sequence},
    {"Signpost Track", dm::TrackType::signposts}, {"Style Track", dm::TrackType::styles},
    {"Tempo Track", dm::TrackType::tempo}, {"TimeSig Track", dm::TrackType::meter},
    {"Wave Track", {}, true}
};
bool available(int row) { return trackChoices[row].type.has_value() || trackChoices[row].wave; }




}

namespace {
std::unique_ptr<SegmentLengthDialogWindow> openLengthDialog(void* owner, const producer::formats::Chunk& segment,
    std::optional<SegmentLengthDialog::PartLength> part, SegmentLengthDialog::Finish finished) {
    auto window = std::make_unique<SegmentLengthDialog>(segment, part);
    if (!window->show(owner, std::move(finished))) return {};
    return window;
}
}

std::unique_ptr<SegmentLengthDialogWindow> segmentLengthDialog(void* owner, const producer::formats::Chunk& segment,
    std::function<void(std::optional<dm::SegmentLengthChoice>)> finished) {
    return openLengthDialog(owner,segment,{},std::move(finished));
}

std::unique_ptr<SegmentLengthDialogWindow> sequenceExtraBarsDialog(void* owner, const producer::formats::Chunk& segment,
    const dm::SequencePart& part,std::function<void(std::optional<dm::SequenceExtraBarsChange>)> finished) {
    const auto complete = [finished=std::move(finished)](auto choice){
        if(!choice){finished(std::nullopt);return;}
        finished(dm::SequenceExtraBarsChange{choice->extensionBars,choice->displayPickupBar});
    };
    return openLengthDialog(owner,segment,SegmentLengthDialog::PartLength{0,part.extensionBars,part.pickupBars!=0},complete);
}
std::unique_ptr<SegmentLengthDialogWindow> patternPartLengthDialog(void* owner,const producer::formats::Chunk& segment,
    const dm::StylePart& part,std::function<void(std::optional<dm::SegmentLengthChoice>)> finished){
    return openLengthDialog(owner,segment,SegmentLengthDialog::PartLength{part.measures,part.extraBars.extension,part.extraBars.pickup},
                            std::move(finished));
}

std::unique_ptr<SegmentTracksWindow> segmentTracksDialog(void* owner, const juce::String& name,
    SegmentTracksWindow::Finish finished) {
    std::vector<ClassicPopupItem> choices;
    choices.reserve(std::size(trackChoices));
    for (int row = 0; row < static_cast<int>(std::size(trackChoices)); ++row) {
        const bool enabled = available(row);
        auto caption = TRANS(trackChoices[row].name);
        if (!enabled) caption += " (" + TRANS("Unavailable") + ")";
        choices.push_back({row, caption.toStdString(), producerJapaneseTextHeight(caption, 11, 12), enabled});
    }
    auto window = std::make_unique<SegmentTracksWindow>(
        TRANS("%s - Add New Tracks").replaceFirstOccurrenceOf("%s", name).toStdString(),
        TRANS("Track types").toStdString(), TRANS("Cancel").toStdString(), std::move(choices));
    if (window->show(owner, finished)) return window;
    finished(std::nullopt);
    return {};
}



bool snapshotPatternLength(const juce::File& file) {
    return file.getParentDirectory().createDirectory()
        && PatternLengthDialog::snapshotCurrent(file.getFullPathName().toRawUTF8());
}

bool snapshotTimeSignature(const juce::File& file) {
    return file.getParentDirectory().createDirectory()
        && TimeSignatureDialog::snapshotCurrent(file.getFullPathName().toRawUTF8());
}

void addSelectedSegmentTracks(producer::formats::Chunk& root, std::vector<int> rows, bool initial) {
    // Initial setup puts Chords before Bands when the two are selected together.
    if (initial && rows.size() >= 2 && trackChoices[rows[0]].type == dm::TrackType::bands
        && trackChoices[rows[1]].type == dm::TrackType::chords)
        std::swap(rows[0], rows[1]);
    for (const auto row : rows) {
        const auto& choice = trackChoices[row];
        if (choice.wave) dm::addWaveTrack(root,false);
        else if (choice.type) {
            const auto type = *choice.type;
            const bool allGroups = type == dm::TrackType::tempo || type == dm::TrackType::scripts;
            const auto track = dm::addTrack(root, type, allGroups ? UINT32_MAX : 1);
            if (*choice.type == dm::TrackType::bands) dm::deleteBandEvent(root, {track, 0});
            if (*choice.type == dm::TrackType::patterns) {
                auto& payload=dm::patternTrackAt(root,track);
                const auto style=dm::inspectStyle(payload);
                const auto& pattern=style.patterns.front();
                constexpr unsigned defaultMeasures=16;
                auto settings=pattern.settings;
                settings.measures=defaultMeasures;
                dm::changeStylePattern(payload,0,pattern.name,settings);
                dm::changeStylePart(payload,pattern.parts.front().part,
                    {pattern.name,settings.meter,defaultMeasures,dm::stylePlayChordScale});
                dm::setStyleVariationReset(payload,0,false);
            }
        }
    }
}
}
