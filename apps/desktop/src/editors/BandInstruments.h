#pragma once

#include "../appearance/MenuModel.h"
#include "../sequence/SequenceRaster.h"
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
MenuModel bandPatchMenu(bool percussion, std::vector<std::uint32_t>& choices);
class ClassicContextMenu;
void openBandPatchMenu(ClassicContextMenu&, void* owner, sequence::Rect anchor,
                       const MenuModel&, bool percussion, std::function<void(int)> perform);
}
