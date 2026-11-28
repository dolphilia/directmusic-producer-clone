#include <producer/music/timeline_meter.h>

enum { ticks_per_whole_note = 768 * 4 };

static int64_t beat_length(const ProducerMeterRegion *region)
{
    return ticks_per_whole_note / region->denominator;
}

static int64_t nonnegative_remainder(int64_t tick, int64_t span)
{
    const int64_t remainder = tick % span;
    return remainder < 0 ? remainder + span : remainder;
}

static size_t region_index(const ProducerMeterRegion *regions, size_t count, int64_t tick)
{
    size_t first = 0;
    while (count > 1) {
        const size_t half = count / 2;
        if (regions[first + half].tick <= tick) {
            first += half;
            count -= half;
        } else {
            count = half;
        }
    }
    return first;
}

bool producer_meter_prepare(ProducerMeterRegion *regions, size_t count)
{
    if (!count || regions[0].tick != 0)
        return false;
    int64_t measure = 1;
    for (size_t i = 0; i < count; ++i) {
        ProducerMeterRegion *region = &regions[i];
        if (!region->beats || !region->denominator || (region->denominator & (region->denominator - 1)) ||
            !region->grids || (i > 0 && region->tick <= regions[i - 1].tick))
            return false;
        if (i > 0) {
            const ProducerMeterRegion *previous = &regions[i - 1];
            const int64_t length = beat_length(previous) * previous->beats;
            const int64_t span = region->tick - previous->tick;
            const int64_t bars = span / length + (span % length != 0);
            if (measure > INT64_MAX - bars)
                return false;
            measure += bars;
        }
        region->measure = measure;
    }
    return true;
}

ProducerMeterPosition producer_meter_position(const ProducerMeterRegion *regions, size_t count, int64_t tick)
{
    const ProducerMeterRegion *region = &regions[region_index(regions, count, tick)];
    const int64_t beat = beat_length(region);
    const int64_t bar = beat * region->beats;
    const int64_t delta = tick - region->tick;
    const int64_t within = nonnegative_remainder(delta, bar);
    const int64_t bars = delta / bar - (delta % bar < 0);
    const int64_t grid = beat / region->grids;
    return (ProducerMeterPosition){region->measure + bars, (int)(within / beat) + 1,
                                  within % beat, beat, bar, grid > 0 ? grid : 1};
}

bool producer_meter_boundary(const ProducerMeterRegion *regions, size_t count, int64_t tick,
                             ProducerMeterPulse pulse, bool at_or_after, int64_t *result)
{
    const size_t index = region_index(regions, count, tick);
    const ProducerMeterRegion *region = &regions[index];
    const int64_t beat = beat_length(region);
    const int64_t span = pulse == PRODUCER_METER_MEASURE ? beat * region->beats : beat;
    const int64_t offset = nonnegative_remainder(tick - region->tick, span);
    int64_t step = at_or_after ? (span - offset) % span : -offset;
    if (pulse == PRODUCER_METER_GRID) {
        /* Integer boundaries distribute all subdivisions across uneven beats. */
        const int64_t grids = region->grids < beat ? region->grids : beat;
        const int64_t grid = at_or_after ? (offset * grids + beat - 1) / beat
                                         : ((offset + 1) * grids - 1) / beat;
        step = grid * beat / grids - offset;
    }
    if (at_or_after && index + 1 < count && tick >= 0 && regions[index + 1].tick - tick < step) {
        *result = regions[index + 1].tick;
        return true;
    }
    if ((step > 0 && tick > INT64_MAX - step) || (step < 0 && tick < INT64_MIN - step))
        return false;
    *result = tick + step;
    return true;
}

bool producer_snap_fixed_grid(int64_t tick, int64_t grid, int64_t *result)
{
    if (grid <= 0) {
        *result = tick;
        return true;
    }
    const int64_t remainder = nonnegative_remainder(tick, grid);
    const int64_t base = tick / grid - (tick % grid < 0);
    const int64_t rounded = base + (remainder >= grid / 2 + grid % 2);
    if (rounded > INT64_MAX / grid || rounded < INT64_MIN / grid)
        return false;
    *result = rounded * grid;
    return true;
}
