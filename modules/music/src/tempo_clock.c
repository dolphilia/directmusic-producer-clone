#include <producer/music/tempo_clock.h>

#include <math.h>

static ProducerTempoResult rounded_tick(long double value, int64_t *output)
{
    const long double boundary = 9223372036854775808.0L;
    value = roundl(value);
    if (!isfinite(value) || value < -boundary || value >= boundary)
        return PRODUCER_TEMPO_CAPACITY_EXCEEDED;
    *output = (int64_t)value;
    return PRODUCER_TEMPO_OK;
}

double producer_tempo_seconds(const ProducerTempoPoint *points, size_t count, int64_t tick)
{
    if (tick < 0)
        return (double)tick * 60.0 / (PRODUCER_CLOCKS_PER_QUARTER * points[0].bpm);

    long double total = 0;
    for (size_t i = 0; i < count && points[i].time < tick; ++i) {
        const int64_t end = i + 1 < count && points[i + 1].time < tick ? points[i + 1].time : tick;
        total += (long double)(end - points[i].time) * 60.0L /
            (PRODUCER_CLOCKS_PER_QUARTER * points[i].bpm);
    }
    return (double)total;
}

ProducerTempoResult producer_tempo_tick(const ProducerTempoPoint *points, size_t count,
    double seconds, int64_t *tick)
{
    if (!isfinite(seconds)) return PRODUCER_TEMPO_INVALID_SECONDS;
    long double remaining = seconds;
    if (seconds < 0)
        return rounded_tick(remaining * PRODUCER_CLOCKS_PER_QUARTER * points[0].bpm / 60.0L, tick);

    for (size_t i = 0; i < count; ++i) {
        const long double rate = PRODUCER_CLOCKS_PER_QUARTER * points[i].bpm / 60.0L;
        const long double span = i + 1 < count
            ? (long double)(points[i + 1].time - points[i].time) / rate : HUGE_VALL;
        if (remaining <= span)
            return rounded_tick(points[i].time + remaining * rate, tick);
        remaining -= span;
    }
    return PRODUCER_TEMPO_INVALID_MAP;
}

ProducerTempoResult producer_tempo_frame(const ProducerTempoPoint *points, size_t count,
    int64_t tick, double sample_rate, int64_t *frame)
{
    if (!isfinite(sample_rate) || sample_rate <= 0) return PRODUCER_TEMPO_INVALID_RATE;
    return rounded_tick((long double)producer_tempo_seconds(points, count, tick) * sample_rate, frame);
}

double producer_tempo_bpm_at(const ProducerTempoPoint *points, size_t count, int64_t tick)
{
    size_t first = 0;
    while (first < count) {
        const size_t middle = first + (count - first) / 2;
        if (points[middle].time > tick) count = middle;
        else first = middle + 1;
    }
    return points[first ? first - 1 : 0].bpm;
}
