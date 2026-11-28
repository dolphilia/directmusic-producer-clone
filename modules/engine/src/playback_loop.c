#include <producer/engine/playback_loop.h>
#include <producer/engine/playback_event_order.h>

static uint64_t frames_until(int64_t start, int64_t end)
{
    return end > start ? (uint64_t)end - (uint64_t)start : 0;
}

static int64_t read_marker(const void *context, size_t index)
{
    const int64_t *markers = context;
    return markers[index];
}

bool producer_playback_marker_delay(const int64_t *markers, size_t count, size_t next_index,
    int64_t frame, ProducerPlaybackLoop loop, bool eligible, uint64_t completed, uint64_t *delay)
{
    const bool next_in_pass = next_index < count && frame < loop.end && markers[next_index] < loop.end;
    if (!producer_playback_can_repeat(eligible, loop.repeats, completed) || next_in_pass) {
        if (next_index >= count) return false;
        *delay = frames_until(frame, markers[next_index]);
        return true;
    }

    const size_t wrapped = producer_playback_lower_bound(count, loop.start, read_marker, markers);
    if (wrapped == count) return false;
    const int64_t marker = markers[wrapped];
    const uint64_t to_seam = frames_until(frame, loop.end);
    const uint64_t distance = frames_until(marker < loop.end ? loop.start : loop.end, marker);
    if (distance > UINT64_MAX - to_seam) return false;
    const uint64_t to_marker = to_seam + distance;
    if (marker < loop.end) {
        *delay = to_marker;
        return true;
    }

    if (loop.repeats == UINT32_MAX) return false;
    const uint64_t remaining = loop.repeats - completed;
    const uint64_t length = frames_until(loop.start, loop.end);
    if (length > (UINT64_MAX - to_marker) / remaining) return false;
    *delay = to_marker + remaining * length;
    return true;
}

uint64_t producer_playback_fold_loop(ProducerPlaybackLoop loop, int64_t *entry, int64_t *elapsed)
{
    const int64_t first = loop.end - *entry;
    const int64_t span = loop.end - loop.start;
    if (!loop.repeats || span <= 0 || first <= 0 || *elapsed < first) return 0;

    *elapsed -= first;
    const uint64_t complete = (uint64_t)(*elapsed / span);
    if (loop.repeats != UINT32_MAX && complete >= loop.repeats) {
        *elapsed -= (int64_t)loop.repeats * span;
        *entry = loop.end;
        return loop.repeats;
    }
    *elapsed %= span;
    *entry = loop.start;
    return complete + 1;
}
