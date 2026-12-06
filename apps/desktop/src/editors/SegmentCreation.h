#pragma once

#include <juce_core/juce_core.h>
#include <producer/formats/directmusic.h>
#include <producer/formats/style.h>
#include "SegmentLengthDialog.h"
#include "SegmentTracksWindow.h"

namespace desktop {
juce::String segmentClockText(std::uint64_t milliseconds);
using SegmentLengthDialogWindow = SegmentLengthDialog;
std::unique_ptr<SegmentLengthDialogWindow> segmentLengthDialog(void* owner,
    const producer::formats::Chunk&,
    std::function<void(std::optional<producer::formats::directmusic::SegmentLengthChoice>)> finished);
std::unique_ptr<SegmentLengthDialogWindow> sequenceExtraBarsDialog(void* owner,
    const producer::formats::Chunk&, const producer::formats::directmusic::SequencePart&,
    std::function<void(std::optional<producer::formats::directmusic::SequenceExtraBarsChange>)> finished);
std::unique_ptr<SegmentTracksWindow> segmentTracksDialog(void* owner, const juce::String& name,
    SegmentTracksWindow::Finish finished);
bool snapshotPatternLength(const juce::File&);
bool snapshotTimeSignature(const juce::File&);
std::unique_ptr<SegmentLengthDialogWindow> patternPartLengthDialog(void* owner,
    const producer::formats::Chunk& segment,const producer::formats::directmusic::StylePart&,
    std::function<void(std::optional<producer::formats::directmusic::SegmentLengthChoice>)> finished);
void addSelectedSegmentTracks(producer::formats::Chunk&, std::vector<int> rows, bool initial);
}
