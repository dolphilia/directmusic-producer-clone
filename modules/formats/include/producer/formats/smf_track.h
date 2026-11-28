#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ProducerSmfTrackCursor {
    size_t offset;
    int64_t tick;
    uint8_t running_status;
} ProducerSmfTrackCursor;

typedef struct ProducerSmfTrackEvent {
    int64_t tick;
    size_t payload_offset;
    size_t payload_size;
    uint8_t status;
    uint8_t meta;
} ProducerSmfTrackEvent;

typedef enum ProducerSmfTrackStatus {
    PRODUCER_SMF_TRACK_EVENT,
    PRODUCER_SMF_TRACK_END,
    PRODUCER_SMF_TRACK_END_MISSING,
    PRODUCER_SMF_TRACK_TRUNCATED,
    PRODUCER_SMF_TRACK_VLQ_TOO_LONG,
    PRODUCER_SMF_TRACK_CLOCK_OVERFLOW,
    PRODUCER_SMF_TRACK_NO_RUNNING_STATUS,
    PRODUCER_SMF_TRACK_CHANNEL_DATA,
    PRODUCER_SMF_TRACK_SYSTEM_STATUS,
    PRODUCER_SMF_TRACK_LENGTH_OUT_OF_BOUNDS,
    PRODUCER_SMF_TRACK_INVALID_END
} ProducerSmfTrackStatus;

/* Return the data byte count for a channel message, or zero for other statuses. */
size_t producer_smf_channel_data_size(uint8_t status);

/* Start with a zero-initialized cursor for each MTrk payload. EVENT and END
   advance the cursor and describe a payload within bytes. Failures leave both
   output objects unchanged. */
ProducerSmfTrackStatus producer_smf_read_track_event(const uint8_t *bytes, size_t size,
    ProducerSmfTrackCursor *cursor, ProducerSmfTrackEvent *event);

typedef enum ProducerSmfWriteStatus {
    PRODUCER_SMF_WRITE_OK,
    PRODUCER_SMF_WRITE_NEGATIVE_TICK,
    PRODUCER_SMF_WRITE_CHANNEL_LENGTH,
    PRODUCER_SMF_WRITE_CHANNEL_DATA,
    PRODUCER_SMF_WRITE_END_EVENT,
    PRODUCER_SMF_WRITE_SYSTEM_STATUS
} ProducerSmfWriteStatus;

ProducerSmfWriteStatus producer_smf_validate_event(int64_t tick, uint8_t status, uint8_t meta,
    const uint8_t *payload, size_t payload_size);

enum { PRODUCER_SMF_EVENT_HEADER_MAX_BYTES = 10 };

/* Write the delta and status header for a validated event, or for the
   synthesized End of Track. Return zero if a VLQ does not fit. */
size_t producer_smf_write_event_header(uint64_t delta, uint8_t status, uint8_t meta,
    size_t payload_size, uint8_t bytes[PRODUCER_SMF_EVENT_HEADER_MAX_BYTES]);

typedef enum ProducerSmfPpqStatus {
    PRODUCER_SMF_PPQ_OK,
    PRODUCER_SMF_PPQ_INVALID,
    PRODUCER_SMF_PPQ_OVERFLOW
} ProducerSmfPpqStatus;

/* Convert a nonnegative tick between PPQ divisions, rounding ties up. */
ProducerSmfPpqStatus producer_smf_rescale_ppq(int64_t tick, unsigned from, unsigned to, int64_t *result);

#ifdef __cplusplus
}
#endif
