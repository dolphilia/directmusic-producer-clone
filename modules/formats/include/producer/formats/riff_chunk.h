#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ProducerRiffChunkStatus {
    PRODUCER_RIFF_CHUNK_OK,
    PRODUCER_RIFF_CHUNK_SHORT_HEADER,
    PRODUCER_RIFF_CHUNK_OUTSIDE_CONTAINER
} ProducerRiffChunkStatus;

typedef struct ProducerRiffChunkBounds {
    size_t payload_begin;
    size_t payload_end;
    size_t next;
    uint8_t padding;
    bool missing_padding;
} ProducerRiffChunkBounds;

/* Offset and container_end are relative to bytes, which holds at least
   container_end bytes. Missing padding is reported separately so callers
   can validate the payload first. */
ProducerRiffChunkStatus producer_riff_chunk_bounds(const uint8_t *bytes, size_t offset,
    size_t container_end, ProducerRiffChunkBounds *bounds);

/* Write the four-byte identifier and little-endian length. Return whether
   the payload needs a padding byte. */
bool producer_riff_write_chunk_header(uint8_t header[8], const char id[4], uint32_t payload_size);

#ifdef __cplusplus
}
#endif
