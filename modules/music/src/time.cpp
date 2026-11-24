#include <producer/music/time.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace producer::music {
namespace {
Tick floorDivide(Tick value,Tick by) {return value/by-(value%by<0?1:0);}
Tick add(Tick a,Tick b) {
    if((b>0&&a>INT64_MAX-b)||(b<0&&a<INT64_MIN-b))throw std::runtime_error("Tick addition overflow");return a+b;
}
Tick multiply(Tick value,Tick positive) {
    if(value>INT64_MAX/positive||value<INT64_MIN/positive)throw std::runtime_error("Tick multiplication overflow");return value*positive;
}
Tick rounded(long double value) {
    constexpr long double boundary=9223372036854775808.0L;
    value=std::round(value);if(!std::isfinite(value)||value < -boundary||value>=boundary)throw std::runtime_error("Tick capacity exceeded");return static_cast<Tick>(value);
}
}
Tick snapTime(Tick value,Tick grid) {
    if(grid<=0)return value;
    auto base=value/grid,remainder=value%grid;if(remainder<0){--base;remainder+=grid;}
    const auto rounded=base+(remainder>=grid/2+grid%2?1:0);
    if(rounded>INT64_MAX/grid||rounded<INT64_MIN/grid)throw std::runtime_error("Snap time overflow");
    return rounded*grid;
}
MeterMap::MeterMap(std::vector<Meter> events) : events_(std::move(events)) {
    for(const auto& meter:events_)if(meter.time<0||!meter.beats||!meter.denominator||
            (meter.denominator&(meter.denominator-1))||!meter.grids)
        throw std::runtime_error("Invalid meter");
    std::stable_sort(events_.begin(),events_.end(),[](auto a,auto b){return a.time<b.time;});
    for(std::size_t i=1;i<events_.size();++i)if(events_[i-1].time==events_[i].time)throw std::runtime_error("Ambiguous meter position");
    if(events_.empty()||events_[0].time!=0)events_.insert(events_.begin(),Meter{});
    measures_.push_back(1);
    for(std::size_t i=1;i<events_.size();++i) {
        const Tick length=clocksPerQuarter*4/events_[i-1].denominator*events_[i-1].beats;
        const auto span=events_[i].time-events_[i-1].time;
        measures_.push_back(measures_.back()+span/length+(span%length?1:0));
    }
}
std::size_t MeterMap::index(Tick tick) const {
    const auto next=std::upper_bound(events_.begin(),events_.end(),tick,[](Tick t,const auto& m){return t<m.time;});
    return next==events_.begin()?0:static_cast<std::size_t>(next-events_.begin()-1);
}
const Meter& MeterMap::at(Tick tick) const {return events_[index(tick)];}
Tick MeterMap::beatLength(Tick tick) const {return clocksPerQuarter*4/at(tick).denominator;}
Tick MeterMap::measureLength(Tick tick) const {return beatLength(tick)*at(tick).beats;}
Tick MeterMap::gridLength(Tick tick) const {return std::max<Tick>(1,beatLength(tick)/at(tick).grids);}
Tick MeterMap::boundaryAtOrAfter(Tick tick,Pulse pulse) const {
    const auto i=index(tick);
    const auto& meter=events_[i];
    const Tick beat=clocksPerQuarter*4/meter.denominator;
    const Tick span=pulse==Pulse::measure?beat*meter.beats:beat;
    auto offset=(tick-meter.time)%span;
    if(offset<0)offset+=span;
    auto ahead=(span-offset)%span;
    if(pulse==Pulse::grid){
        // Place the requested number of grids across a beat even when its
        // tick length is not divisible by the subdivision count.
        const auto grids=std::min<Tick>(meter.grids,beat);
        const auto index=(offset*grids+beat-1)/beat;
        ahead=index*beat/grids-offset;
    }
    if(i+1<events_.size()&&tick>=0&&events_[i+1].time-tick<ahead)return events_[i+1].time;
    return add(tick,ahead);
}
Tick MeterMap::boundaryAtOrBefore(Tick tick,Pulse pulse) const {
    const auto& meter=at(tick);
    const Tick beat=clocksPerQuarter*4/meter.denominator;
    const auto span=pulse==Pulse::measure?beat*meter.beats:beat;
    auto offset=(tick-meter.time)%span;
    if(offset<0)offset+=span;
    if(pulse==Pulse::grid){
        const auto grids=std::min<Tick>(meter.grids,beat);
        const auto grid=((offset+1)*grids-1)/beat;
        offset-=grid*beat/grids;
    }
    return add(tick,-offset);
}
MusicalPosition MeterMap::position(Tick tick) const {
    const auto i=index(tick);const auto& meter=events_[i];const Tick beat=clocksPerQuarter*4/meter.denominator,bar=beat*meter.beats;
    const auto delta=tick-meter.time;auto bars=delta/bar,within=delta%bar;if(within<0){--bars;within+=bar;}
    return {add(measures_[i],bars),static_cast<int>(within/beat)+1,within%beat};
}
Tick MeterMap::measureStart(Tick tick) const {const auto i=index(tick);return add(events_[i].time,multiply(floorDivide(tick-events_[i].time,measureLength(tick)),measureLength(tick)));}
std::size_t MeterMap::measureIndex(Tick measure) const {
    const auto next=std::upper_bound(measures_.begin(),measures_.end(),measure);
    return next==measures_.begin()?0:static_cast<std::size_t>(next-measures_.begin()-1);
}
Tick MeterMap::time(MusicalPosition pos) const {
    const auto i=measureIndex(pos.measure);
    const auto& meter=events_[i];const Tick beat=clocksPerQuarter*4/meter.denominator;
    if(pos.beat<1||pos.beat>meter.beats||pos.tick<0||pos.tick>=beat)throw std::runtime_error("Invalid musical position");
    const auto bars=add(pos.measure,-measures_[i]),length=beat*meter.beats,within=(pos.beat-1)*beat+pos.tick;
    // A negative measure may start just below INT64_MIN although its final
    // position fits. Fold the positive remainder before multiplying.
    const auto tick=bars<0&&within>0?add(multiply(bars+1,length),within-length):
        add(add(events_[i].time,multiply(bars,length)),within);
    if(i+1<events_.size()&&tick>=events_[i+1].time)throw std::runtime_error("Position is outside truncated measure");
    return tick;
}
GridPosition MeterMap::gridPosition(Tick tick) const {
    const auto p=position(tick);
    const auto beat=beatLength(tick);
    const auto grids=std::min<Tick>(at(tick).grids,beat);
    const auto grid=((p.tick+1)*grids-1)/beat;
    return {p.measure,p.beat,static_cast<int>(grid+1),p.tick-grid*beat/grids};
}
Tick MeterMap::gridTime(GridPosition pos) const {
    const auto& meter=events_[measureIndex(pos.measure)];
    const Tick beat=clocksPerQuarter*4/meter.denominator;
    const auto grids=std::min<Tick>(meter.grids,beat);
    if(pos.grid<1||pos.grid>grids)throw std::runtime_error("Grid is outside the beat");
    const auto begin=(pos.grid-1)*beat/grids;
    const auto end=pos.grid*beat/grids;
    if(pos.tick<0||pos.tick>=end-begin)throw std::runtime_error("Tick is outside the grid");
    return time({pos.measure,pos.beat,begin+pos.tick});
}
TempoMap::TempoMap(std::vector<Tempo> events) : events_(std::move(events)) {
    for (const auto& event : events_)
        if (event.time < 0 || !std::isfinite(event.bpm) || event.bpm <= 0.0 || event.bpm > 10000.0)
            throw std::runtime_error("Invalid tempo event");
    std::stable_sort(events_.begin(), events_.end(), [](auto a, auto b) { return a.time < b.time; });
    for (std::size_t i = 1; i < events_.size(); ++i)
        if (events_[i - 1].time == events_[i].time) throw std::runtime_error("Ambiguous tempo position");
    if (events_.empty() || events_.front().time != 0) events_.insert(events_.begin(), {0, 120.0});
}

TempoMap TempoMap::scaled(double factor) const {
    auto result = *this;
    for (auto& event : result.events_) {
        event.bpm *= factor;
        if (!std::isfinite(event.bpm) || event.bpm <= 0.0)
            throw std::runtime_error("Invalid scaled tempo");
    }
    return result;
}

double TempoMap::seconds(Tick tick) const {
    if (tick < 0) return static_cast<double>(tick) * 60.0 / (clocksPerQuarter * events_.front().bpm);
    long double total = 0;
    for (std::size_t i = 0; i < events_.size() && events_[i].time < tick; ++i) {
        const auto end = i + 1 < events_.size() ? std::min(tick, events_[i + 1].time) : tick;
        total += static_cast<long double>(end - events_[i].time) * 60.0L / (clocksPerQuarter * events_[i].bpm);
    }
    return static_cast<double>(total);
}

Tick TempoMap::ticks(double value) const {
    if (!std::isfinite(value)) throw std::runtime_error("Invalid seconds");
    long double remaining = value;
    if (value < 0) {
        const long double result = remaining * clocksPerQuarter * events_.front().bpm / 60.0L;
        return rounded(result);
    }
    for (std::size_t i = 0; i < events_.size(); ++i) {
        const auto rate = clocksPerQuarter * events_[i].bpm / 60.0L;
        const auto span = i + 1 < events_.size()
            ? static_cast<long double>(events_[i + 1].time - events_[i].time) / rate
            : std::numeric_limits<long double>::infinity();
        if (remaining <= span) {
            const auto result = events_[i].time + remaining * rate;
            return rounded(result);
        }
        remaining -= span;
    }
    throw std::runtime_error("Invalid tempo map");
}

std::int64_t TempoMap::sample(Tick tick, double sampleRate) const {
    if (!std::isfinite(sampleRate) || sampleRate <= 0) throw std::runtime_error("Invalid sample rate");
    const long double result = static_cast<long double>(seconds(tick)) * sampleRate;
    return rounded(result);
}

double TempoMap::bpmAt(Tick tick) const {
    const auto next = std::upper_bound(events_.begin(), events_.end(), tick,
        [](auto value, auto event) { return value < event.time; });
    return (next == events_.begin() ? events_.front() : *std::prev(next)).bpm;
}
}
