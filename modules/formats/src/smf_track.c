#include <producer/formats/smf_track.h>
#include <producer/formats/smf_vlq.h>

size_t producer_smf_channel_data_size(uint8_t status)
{
    if (status < 0x80 || status >= 0xf0) return 0;
    const uint8_t kind = status & 0xf0;
    return kind == 0xc0 || kind == 0xd0 ? 1 : 2;
}

static ProducerSmfTrackStatus read_vlq(const uint8_t *bytes, size_t size, size_t *at, uint32_t *value)
{
    size_t count;
    const ProducerSmfVlqStatus status = producer_smf_read_vlq(bytes + *at, size - *at, value, &count);
    if (status == PRODUCER_SMF_VLQ_TRUNCATED) return PRODUCER_SMF_TRACK_TRUNCATED;
    if (status == PRODUCER_SMF_VLQ_TOO_LONG) return PRODUCER_SMF_TRACK_VLQ_TOO_LONG;
    *at += count;
    return PRODUCER_SMF_TRACK_EVENT;
}

ProducerSmfTrackStatus producer_smf_read_track_event(const uint8_t *bytes, size_t size,
    ProducerSmfTrackCursor *cursor, ProducerSmfTrackEvent *event)
{
    size_t at = cursor->offset;
    if (at >= size) return PRODUCER_SMF_TRACK_END_MISSING;

    uint32_t delta;
    ProducerSmfTrackStatus result = read_vlq(bytes, size, &at, &delta);
    if (result != PRODUCER_SMF_TRACK_EVENT) return result;
    if (cursor->tick > INT64_MAX - delta) return PRODUCER_SMF_TRACK_CLOCK_OVERFLOW;
    if (at == size) return PRODUCER_SMF_TRACK_TRUNCATED;

    ProducerSmfTrackEvent parsed = {.tick = cursor->tick + delta, .status = bytes[at]};
    if (parsed.status < 0x80) {
        parsed.status = cursor->running_status;
        if (!producer_smf_channel_data_size(parsed.status)) return PRODUCER_SMF_TRACK_NO_RUNNING_STATUS;
    } else {
        ++at;
    }

    uint8_t running_status = 0;
    size_t count = producer_smf_channel_data_size(parsed.status);
    if (count) {
        if (size - at < count) return PRODUCER_SMF_TRACK_TRUNCATED;
        for (size_t i = 0; i < count; ++i)
            if (bytes[at + i] > 127) return PRODUCER_SMF_TRACK_CHANNEL_DATA;
        running_status = parsed.status;
    } else {
        if (parsed.status == 0xff) {
            if (at == size) return PRODUCER_SMF_TRACK_TRUNCATED;
            parsed.meta = bytes[at++];
        } else if (parsed.status != 0xf0 && parsed.status != 0xf7) {
            return PRODUCER_SMF_TRACK_SYSTEM_STATUS;
        }
        uint32_t length;
        result = read_vlq(bytes, size, &at, &length);
        if (result != PRODUCER_SMF_TRACK_EVENT) return result;
        if (length > size - at) return PRODUCER_SMF_TRACK_LENGTH_OUT_OF_BOUNDS;
        count = length;
        if (parsed.status == 0xff && parsed.meta == 0x2f) {
            if (count || at != size) return PRODUCER_SMF_TRACK_INVALID_END;
            result = PRODUCER_SMF_TRACK_END;
        }
    }

    parsed.payload_offset = at;
    parsed.payload_size = count;
    *event = parsed;
    *cursor = (ProducerSmfTrackCursor){at + count, parsed.tick, running_status};
    return result;
}

ProducerSmfWriteStatus producer_smf_validate_event(int64_t tick, uint8_t status, uint8_t meta,
    const uint8_t *payload, size_t payload_size)
{
    if (tick < 0) return PRODUCER_SMF_WRITE_NEGATIVE_TICK;
    const size_t count = producer_smf_channel_data_size(status);
    if (count) {
        if (payload_size != count) return PRODUCER_SMF_WRITE_CHANNEL_LENGTH;
        for (size_t i = 0; i < count; ++i)
            if (payload[i] > 127) return PRODUCER_SMF_WRITE_CHANNEL_DATA;
    } else if (status == 0xff) {
        if (meta == 0x2f) return PRODUCER_SMF_WRITE_END_EVENT;
    } else if (status != 0xf0 && status != 0xf7) {
        return PRODUCER_SMF_WRITE_SYSTEM_STATUS;
    }
    return PRODUCER_SMF_WRITE_OK;
}

size_t producer_smf_write_event_header(uint64_t delta, uint8_t status, uint8_t meta,
    size_t payload_size, uint8_t bytes[PRODUCER_SMF_EVENT_HEADER_MAX_BYTES])
{
    size_t count = producer_smf_write_vlq(delta, bytes);
    if (!count) return 0;
    bytes[count++] = status;
    if (status == 0xff) bytes[count++] = meta;
    if (status == 0xff || status == 0xf0 || status == 0xf7) {
        const size_t length_bytes = producer_smf_write_vlq(payload_size, bytes + count);
        if (!length_bytes) return 0;
        count += length_bytes;
    }
    return count;
}

ProducerSmfPpqStatus producer_smf_rescale_ppq(int64_t tick, unsigned from, unsigned to, int64_t *result)
{
    if (tick < 0 || !from || !to || from > 32767 || to > 32767) return PRODUCER_SMF_PPQ_INVALID;
    const int64_t whole = tick / from;
    const int64_t remainder = tick % from;
    if (whole > INT64_MAX / to) return PRODUCER_SMF_PPQ_OVERFLOW;
    const int64_t base = whole * to;
    const int64_t fraction = (remainder * to + from / 2) / from;
    if (base > INT64_MAX - fraction) return PRODUCER_SMF_PPQ_OVERFLOW;
    *result = base + fraction;
    return PRODUCER_SMF_PPQ_OK;
}
