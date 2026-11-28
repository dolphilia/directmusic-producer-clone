#include <producer/engine/playback_event_order.h>

#include <stdlib.h>

static int compare_events(const void *first, const void *second)
{
    const ProducerPlaybackEventKey *a = first;
    const ProducerPlaybackEventKey *b = second;
    if (a->frame != b->frame) return a->frame < b->frame ? -1 : 1;
    if (a->control != b->control) return a->control ? -1 : 1;
    if (a->priority != b->priority) return a->priority < b->priority ? -1 : 1;
    if (a->on != b->on) return a->on ? 1 : -1;
    if (a->id != b->id) return a->id < b->id ? -1 : 1;
    return (a->original_index > b->original_index) - (a->original_index < b->original_index);
}

void producer_playback_sort_events(ProducerPlaybackEventKey *keys, size_t count)
{
    if (count > 1) qsort(keys, count, sizeof(*keys), compare_events);
}

size_t producer_playback_take_event(ProducerPlaybackEventHead score, int64_t score_frame,
    size_t *score_cursor, ProducerPlaybackEventHead wall, int64_t wall_frame, size_t *wall_cursor)
{
    const bool score_due = score.index != SIZE_MAX && score.frame <= score_frame;
    const bool wall_due = wall.index != SIZE_MAX && wall.frame <= wall_frame;
    if (score_due && (!wall_due || score.index < wall.index)) {
        ++*score_cursor;
        return score.index;
    }
    if (wall_due) {
        ++*wall_cursor;
        return wall.index;
    }
    return SIZE_MAX;
}

size_t producer_playback_lower_bound(size_t count, int64_t frame,
    ProducerPlaybackReadFrame read_frame, const void *context)
{
    size_t first = 0;
    while (first < count) {
        const size_t middle = first + (count - first) / 2;
        if (read_frame(context, middle) < frame) first = middle + 1;
        else count = middle;
    }
    return first;
}
