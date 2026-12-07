#pragma once
#include <map>

#include "../appearance/MenuModel.h"
#include "../sequence/SequenceRaster.h"
#include <producer/formats/band.h>

namespace desktop {
inline constexpr int bandOtherDls=1000;
inline constexpr int bandHalionProgram=1001;
using HalionProgramSelected=std::function<void(producer::formats::directmusic::HalionProgramReference,int)>;
using ChooseHalionProgram=std::function<void(const producer::formats::directmusic::BandInstrument&,HalionProgramSelected)>;
struct BandDlsPatchDisplay {
    juce::String name;
    producer::music::KeyMask keys{};
};
juce::String bandPatchName(const producer::formats::directmusic::BandInstrument&);
juce::String bandPanName(int value);
void setStandardBandPatch(producer::formats::directmusic::BandInstrument&,std::uint32_t patch);
void setHalionBandProgram(producer::formats::directmusic::BandInstrument&,
                          producer::formats::directmusic::HalionProgramReference,int gmNumber);
using BandSoundNames=std::map<std::uint8_t,juce::String>;
juce::String bandGmSoundName(const producer::formats::directmusic::BandInstrument&,const BandSoundNames&);
MenuModel bandPatchMenu(bool percussion, std::vector<std::uint32_t>& choices,const BandSoundNames& gmSounds={},
                        bool halionPrograms=false);
class ClassicContextMenu;
void openBandPatchMenu(ClassicContextMenu&, void* owner, sequence::Rect anchor,
                       const MenuModel&, bool percussion, std::function<void(int)> perform);
}
