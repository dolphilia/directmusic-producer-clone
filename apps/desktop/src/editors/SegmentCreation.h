#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <producer/formats/directmusic.h>
#include <producer/formats/style.h>

namespace desktop {
juce::String segmentClockText(std::uint64_t milliseconds);
std::unique_ptr<juce::DialogWindow> segmentLengthDialog(juce::Component& owner,
    const producer::formats::Chunk&,
    std::function<void(std::optional<producer::formats::directmusic::SegmentLengthChoice>)> finished);
std::unique_ptr<juce::DialogWindow> sequenceExtraBarsDialog(juce::Component& owner,
    const producer::formats::Chunk&, const producer::formats::directmusic::SequencePart&,
    std::function<void(std::optional<producer::formats::directmusic::SequenceExtraBarsChange>)> finished);
std::unique_ptr<juce::DialogWindow> segmentTracksDialog(juce::Component& owner, const juce::String& name,
    std::function<void(std::optional<std::vector<int>>)> finished);
std::unique_ptr<juce::DialogWindow> sequenceControllerDialog(juce::Component& owner,
    const std::vector<producer::music::Controller>& existing,
    std::function<void(std::optional<producer::music::Controller>)> finished);
std::unique_ptr<juce::DialogWindow> timeSignatureDialog(juce::Component& owner,producer::music::Meter,
    std::function<void(std::optional<producer::music::Meter>)> finished);
std::unique_ptr<juce::DialogWindow> patternLengthDialog(juce::Component& owner,unsigned measures,
    std::function<void(std::optional<unsigned>)> finished);
std::unique_ptr<juce::DialogWindow> patternPartLengthDialog(juce::Component& owner,
    const producer::formats::Chunk& segment,const producer::formats::directmusic::StylePart&,
    std::function<void(std::optional<producer::formats::directmusic::SegmentLengthChoice>)> finished);
std::unique_ptr<juce::DialogWindow> patternMeterDialog(juce::Component& owner,
    producer::formats::directmusic::StyleMeter,
    std::function<void(std::optional<producer::formats::directmusic::StyleMeter>)> finished);
void addSelectedSegmentTracks(producer::formats::Chunk&, std::vector<int> rows, bool initial);
}
