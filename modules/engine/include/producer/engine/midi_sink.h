#pragma once
#include <producer/music/midi.h>
#include <compare>
#include <cstddef>
#include <cstdint>
namespace producer::engine {
struct LiveMidi {
    music::MidiMessage message;
    int offset=0;
    bool echo=false;
    std::uint64_t generation=0;
    bool thru=false,outputMuted=false,monitorOnly=false;
};
enum class MidiBoundary { loop,stop };
class MidiSink {
public:
    virtual ~MidiSink()=default;
    virtual void send(music::MidiMessage,int sampleOffset) noexcept=0;
    virtual void reset(int sampleOffset) noexcept=0;
    virtual void muteChannel(std::uint32_t pchannel,int sampleOffset) noexcept {
        send({pchannel,0xb0,120,0},sampleOffset);
    }
    virtual bool acceptsInput(std::uint64_t) const noexcept {return true;}
    virtual void input(const LiveMidi&,music::Tick,std::uint64_t pass,bool recordable,int sampleOffset) noexcept=0;
    virtual void boundary(MidiBoundary,music::Tick end,music::Tick restart,std::uint64_t pass,int sampleOffset) noexcept=0;
};

struct PerformanceMidiClock {
    double bpm=0; // Zero means no clock is available for capture.
    std::uint8_t beats=4,denominator=4;
    std::int64_t countInBeatFrames=0; // Nonzero during count-in, at the click's sample-rounded beat interval.
    bool operator==(const PerformanceMidiClock&) const=default;
};

struct PerformanceMidiSource {
    unsigned renderer=0,layer=0;
    auto operator<=>(const PerformanceMidiSource&) const=default;
};

class PerformanceMidiSink {
public:
    virtual ~PerformanceMidiSink()=default;
    // A note ID pairs its release with the onset's actual PChannel and pitch.
    // IDs are local to a layer and are retired by reset().
    virtual void message(PerformanceMidiSource,std::uint64_t frame,music::MidiMessage,bool initialization,
                         std::size_t noteId=SIZE_MAX) noexcept=0;
    virtual void sampledNote(PerformanceMidiSource source,std::uint64_t frame,music::MidiMessage midi,
                             std::size_t noteId) noexcept {
        message(source,frame,midi,false,noteId);
    }
    virtual void reset(PerformanceMidiSource,std::uint64_t frame) noexcept=0;
    virtual void muteChannel(std::uint64_t,std::uint32_t) noexcept {}
    virtual void clock(unsigned source,std::uint64_t frame,PerformanceMidiClock) noexcept=0;
    virtual void loopBoundary(unsigned,std::uint64_t) noexcept {}
    virtual void endBlock(std::uint64_t endFrame) noexcept=0;
    virtual void outputStopped() noexcept=0;
};
}
