#include <producer/engine/playback_clock.h>

#include <math.h>

static bool clock_frame(long double time, double sample_rate, double speed,
    long double units_per_second, int64_t *frame)
{
    if (!isfinite(sample_rate) || sample_rate <= 0 || !isfinite(speed) || speed <= 0)
        return false;
    const long double position = time * sample_rate / (units_per_second * speed);
    if (!isfinite(position) || fabsl(position) > (long double)INT64_MAX / 2)
        return false;
    *frame = (int64_t)llroundl(position);
    return true;
}

bool producer_playback_milliseconds_frame(int64_t milliseconds, double sample_rate,
    double speed, int64_t *frame)
{
    return clock_frame(milliseconds, sample_rate, speed, 1000.0L, frame);
}

bool producer_playback_reference_frame(uint64_t reference_time, double sample_rate,
    double speed, int64_t *frame)
{
    return reference_time <= INT64_MAX &&
        clock_frame(reference_time, sample_rate, speed, 10000000.0L, frame);
}

void producer_playback_advance(const ProducerPlaybackTempoPoint *points, size_t count,
    double shared_bpm, bool fixed_clock, int64_t limit, int64_t *score_frame,
    int64_t *wall_frame, double *fraction, size_t *tempo_index)
{
    if (*wall_frame < INT64_MAX) ++*wall_frame;
    int64_t frame = *score_frame;
    size_t tempo = *tempo_index;
    if (shared_bpm == 0 || fixed_clock) {
        ++frame;
    } else {
        /* Spend one output sample's worth of musical time across local
           tempo intervals, keeping partial frames between samples. */
        while (shared_bpm > 0 && frame < limit) {
            const double bpm = points[tempo].bpm;
            const int64_t end = tempo + 1 < count && points[tempo + 1].frame < limit
                ? points[tempo + 1].frame : limit;
            const double available = (double)(end - frame) - *fraction;
            const double advance = shared_bpm / bpm;
            if (advance + 1e-9 >= available) {
                frame = end;
                *fraction = 0;
                const double remaining = shared_bpm - available * bpm;
                shared_bpm = remaining > 0 ? remaining : 0;
                if (tempo + 1 < count) ++tempo;
            } else {
                const double step = *fraction + advance;
                const int64_t whole = (int64_t)floor(step + 1e-9);
                frame += whole;
                const double remainder = step - (double)whole;
                *fraction = remainder > 0 ? remainder : 0;
                break;
            }
        }
    }
    while (tempo + 1 < count && frame >= points[tempo + 1].frame) ++tempo;
    *score_frame = frame;
    *tempo_index = tempo;
}
