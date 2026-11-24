#pragma once
#include <producer/engine/midi_devices.h>
#include <map>
#include <deque>
#include <tuple>
namespace producer::engine {
// UI-side assembler. Each loop pass remains separate so overlapping keys in
// successive passes cannot change their FIFO Note On/Off pairing.
class MidiTake {
public:
    explicit MidiTake(std::uint64_t session):session_(session){}
    void add(const MidiCapture&);
    void finish(music::Tick);
    const std::vector<std::vector<music::TimedMidi>>& passes() const noexcept{return passes_;}
    bool stopped() const noexcept{return stopped_;}
private:
    struct Key {std::uint32_t channel;std::uint8_t pitch;bool operator<(const Key& other) const{return std::tie(channel,pitch)<std::tie(other.channel,other.pitch);}};
    std::uint64_t session_;bool stopped_=false;std::size_t total_=0;
    music::Tick last_=0;
    std::map<Key,std::deque<std::uint8_t>> keys_;
    std::map<std::tuple<std::uint32_t,std::uint8_t,std::uint8_t>,music::MidiMessage> controls_;
    std::vector<music::TimedMidi> current_;
    std::vector<std::vector<music::TimedMidi>> passes_;
    void closePass(music::Tick);
};
}
