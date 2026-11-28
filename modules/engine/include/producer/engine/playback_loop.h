#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ProducerPlaybackLoop {
    int64_t start;
    int64_t end;
    uint32_t repeats;
} ProducerPlaybackLoop;

static inline bool producer_playback_can_repeat(bool eligible, uint32_t repeats, uint64_t completed)
{
    return eligible && (repeats == UINT32_MAX || completed < repeats);
}

/* markers are ordered frame positions. next_index is the renderer's first
   unconsumed marker, possibly already due after advancing multiple frames.
   Leave delay unchanged when no marker can be reached in the output range. */
bool producer_playback_marker_delay(const int64_t *markers, size_t count, size_t next_index,
    int64_t frame, ProducerPlaybackLoop loop, bool eligible, uint64_t completed, uint64_t *delay);

/* Fold elapsed time from a nonnegative entry through the authored loop.
   Positions and elapsed time use either frames or ticks, consistently. */
uint64_t producer_playback_fold_loop(ProducerPlaybackLoop loop, int64_t *entry, int64_t *elapsed);

#ifdef __cplusplus
}
#endif
