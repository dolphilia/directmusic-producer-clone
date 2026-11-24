#pragma once
#include <producer/formats/directmusic.h>
#include <producer/formats/smf.h>

namespace producer::formats {
struct MidiImport {
    Chunk segment;
    unsigned sourceTracks=0,notes=0,controllers=0,retainedEvents=0;
    std::vector<std::string> notices;
};
struct MidiExport {Bytes bytes;unsigned notes=0,controllers=0,retainedEvents=0;std::vector<std::string> notices;};
MidiImport importMidi(ByteView,const std::string& name);
MidiExport exportMidi(const Chunk& segment);
void appendMidiTake(Chunk& segment,std::size_t track,const std::vector<music::TimedMidi>&);
}
