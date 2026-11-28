#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Convert physical track positions and 100 ns reference times to frames
   at the selected playback speed. Leave frame unchanged on failure. */
bool producer_playback_milliseconds_frame(int64_t milliseconds, double sample_rate,
    double speed, int64_t *frame);
bool producer_playback_reference_frame(uint64_t reference_time, double sample_rate,
    double speed, int64_t *frame);

typedef struct ProducerPlaybackTempoPoint {
    int64_t frame;
    double bpm;
    int64_t tick;
} ProducerPlaybackTempoPoint;

/* Advance by one output sample. The tempo points are in frame order with
   at least one point, and tempo_index identifies the current interval.
   limit is the caller's end frame for shared-tempo playback. */
void producer_playback_advance(const ProducerPlaybackTempoPoint *points, size_t count,
    double shared_bpm, bool fixed_clock, int64_t limit, int64_t *score_frame,
    int64_t *wall_frame, double *fraction, size_t *tempo_index);

#ifdef __cplusplus
}
#endif
