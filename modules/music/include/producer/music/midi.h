#pragma once
#include <producer/music/time.h>
#include <optional>
namespace producer::music {
inline constexpr unsigned firstAssignableController=102;
inline constexpr unsigned lastAssignableController=119;

enum class ArticulationMode : std::uint8_t { none, keySwitch, heldKey, controller, releaseKey };

struct MidiMessage {
    std::uint32_t channel=0;
    std::uint8_t status=0x90,data1=60,data2=96;
    // Host-only Program identity. MIDI ports and files use the three MIDI bytes.
    std::uint64_t instrumentProgram=0;
    ArticulationMode articulation=ArticulationMode::none;
    bool noteExpression=false;
    bool operator==(const MidiMessage&) const = default;
};
// Initialization (0) precedes timeline controls (1) at the same clock.
// Band program changes can also carry the DirectMusic percussion bit for internal synthesis.
struct TimedMidi {Tick time=0;MidiMessage message;std::uint8_t priority=1;std::uint32_t groups=1;bool milliseconds=false;std::optional<bool> percussion={};};
inline bool validMidi(MidiMessage m) noexcept {
    return m.channel<0xfffffffcu&&m.status>=0x80&&m.status<=0xe0&&!(m.status&15)&&m.data1<128&&m.data2<128;
}
}
