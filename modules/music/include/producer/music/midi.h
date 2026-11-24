#pragma once
#include <producer/music/time.h>
#include <optional>
namespace producer::music {
struct MidiMessage {
    std::uint32_t channel=0;
    std::uint8_t status=0x90,data1=60,data2=96;
    bool operator==(const MidiMessage&) const = default;
};
// Initialization (0) precedes timeline controls (1) at the same clock.
// Band program changes can also carry the DirectMusic percussion bit for internal synthesis.
struct TimedMidi {Tick time=0;MidiMessage message;std::uint8_t priority=1;std::uint32_t groups=1;bool milliseconds=false;std::optional<bool> percussion={};};
inline bool validMidi(MidiMessage m) noexcept {
    return m.channel<0xfffffffcu&&m.status>=0x80&&m.status<=0xe0&&!(m.status&15)&&m.data1<128&&m.data2<128;
}
}
