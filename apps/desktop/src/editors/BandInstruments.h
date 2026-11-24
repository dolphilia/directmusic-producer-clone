#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <producer/formats/band.h>

namespace desktop {
inline constexpr int bandOtherDls=1000;
struct BandDlsPatchDisplay {
    juce::String name;
    producer::music::KeyMask keys{};
};
juce::String bandPatchName(const producer::formats::directmusic::BandInstrument&);
juce::String bandPanName(int value);
void setStandardBandPatch(producer::formats::directmusic::BandInstrument&,std::uint32_t patch);
juce::PopupMenu bandPatchMenu(bool percussion,std::vector<std::uint32_t>& choices);
}
