#pragma once

#include <producer/formats/band.h>

namespace producer::formats::directmusic {
inline constexpr auto sequenceArticulationList="hars";
inline constexpr auto sequenceArticulationDefinition="harp";

struct SequenceArticulation {
    std::uint32_t pchannel=0,patch=0;
    std::optional<HalionProgramReference> program;
    std::string name;
    music::ArticulationMode mode=music::ArticulationMode::keySwitch;
    std::uint8_t number=0,value=100;
    bool operator==(const SequenceArticulation&) const=default;
};

struct SequenceArticulationPoint {
    music::Tick time=0;
    std::size_t definition=0;
    bool release=false;
    bool operator==(const SequenceArticulationPoint&) const=default;
};

struct SequenceArticulations {
    std::vector<SequenceArticulation> definitions;
    std::vector<SequenceArticulationPoint> points;
    bool operator==(const SequenceArticulations&) const=default;
};

struct SequenceArticulationTrack {
    std::size_t track;
    std::uint32_t groups;
    bool milliseconds;
    SequenceArticulations articulations;
};

SequenceArticulations inspectSequenceArticulations(const Chunk& sequenceTrack);
void setSequenceArticulations(Chunk& segment,std::size_t track,const SequenceArticulations&);
std::vector<music::TimedMidi> sequenceArticulationMidi(std::span<const SequenceArticulationTrack>);
}
