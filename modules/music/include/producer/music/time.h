#pragma once

#include <producer/music/tempo_clock.h>
#include <cstdint>
#include <vector>

namespace producer::music {
using Tick = std::int64_t;
inline constexpr Tick clocksPerQuarter = PRODUCER_CLOCKS_PER_QUARTER;

struct Note {
    Tick time = 0;
    Tick duration = clocksPerQuarter;
    std::uint32_t channel = 0;
    std::uint8_t pitch = 60;
    std::uint8_t velocity = 96;
    Tick logicalTime = 0;
    std::int16_t offset = 0;
    std::uint8_t releaseVelocity = 0;
    std::uint32_t groups = 1;
    bool milliseconds = false;
};

using Tempo = ProducerTempoPoint;
struct Meter { Tick time = 0; std::uint8_t beats = 4, denominator = 4; std::uint16_t grids = 4; };
struct MusicalPosition { Tick measure = 1; int beat = 1; Tick tick = 0; };
struct GridPosition {
    Tick measure=1;
    int beat=1,grid=1;
    Tick tick=0;
    bool operator==(const GridPosition&) const=default;
};
enum class Pulse { grid, beat, measure };

class MeterMap {
public:
    explicit MeterMap(std::vector<Meter> events = {});
    MusicalPosition position(Tick) const;
    Tick time(MusicalPosition) const;
    GridPosition gridPosition(Tick) const;
    Tick gridTime(GridPosition) const;
    Tick measureStart(Tick) const;
    Tick beatLength(Tick) const;
    Tick measureLength(Tick) const;
    Tick gridLength(Tick) const;
    Tick boundaryAtOrAfter(Tick, Pulse) const;
    Tick boundaryAtOrBefore(Tick, Pulse) const;
    const Meter& at(Tick) const;
    const std::vector<Meter>& events() const noexcept { return events_; }
private:
    std::vector<Meter> events_;
    std::vector<Tick> measures_;
    std::size_t index(Tick) const;
    std::size_t measureIndex(Tick) const;
};
Tick snapTime(Tick value, Tick grid);

class TempoMap {
public:
    explicit TempoMap(std::vector<Tempo> events = {{0, 120.0}});
    TempoMap scaled(double factor) const;
    double seconds(Tick tick) const;
    Tick ticks(double seconds) const;
    std::int64_t sample(Tick tick, double sampleRate) const;
    double bpmAt(Tick tick) const;
    const std::vector<Tempo>& events() const noexcept { return events_; }
private:
    std::vector<Tempo> events_;
};
}
