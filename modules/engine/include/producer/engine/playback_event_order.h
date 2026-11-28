#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ProducerPlaybackEventKey {
    int64_t frame;
    size_t id;
    size_t original_index;
    uint8_t priority;
    bool control;
    bool on;
} ProducerPlaybackEventKey;

/* original_index is the event's position before sorting. It breaks ties
   so even events with identical keys keep their authored order. */
void producer_playback_sort_events(ProducerPlaybackEventKey *keys, size_t count);

typedef struct ProducerPlaybackEventHead {
    size_t index;
    int64_t frame;
} ProducerPlaybackEventHead;

/* The heads are indices into the same sorted event list. SIZE_MAX marks
   an exhausted lane. Advance only the cursor of the selected event. */
size_t producer_playback_take_event(ProducerPlaybackEventHead score, int64_t score_frame,
    size_t *score_cursor, ProducerPlaybackEventHead wall, int64_t wall_frame, size_t *wall_cursor);

typedef int64_t (*ProducerPlaybackReadFrame)(const void *context, size_t index);

/* Find the first position at or after frame on an already ordered lane. */
size_t producer_playback_lower_bound(size_t count, int64_t frame,
    ProducerPlaybackReadFrame read_frame, const void *context);

#ifdef __cplusplus
}
#endif
