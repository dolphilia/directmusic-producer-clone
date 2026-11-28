#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    PRODUCER_SMF_CHUNK_HEADER_BYTES = 8,
    PRODUCER_SMF_FILE_FIELDS_BYTES = 6
};

typedef enum ProducerSmfContainerStatus {
    PRODUCER_SMF_CONTAINER_OK,
    PRODUCER_SMF_CONTAINER_OUT_OF_BOUNDS,
    PRODUCER_SMF_CONTAINER_TRUNCATED_LENGTH,
    PRODUCER_SMF_CONTAINER_MISSING_HEADER,
    PRODUCER_SMF_CONTAINER_SHORT_HEADER,
    PRODUCER_SMF_CONTAINER_FORMAT_TRACKS,
    PRODUCER_SMF_CONTAINER_SMPTE,
    PRODUCER_SMF_CONTAINER_ZERO_PPQ
} ProducerSmfContainerStatus;

typedef struct ProducerSmfFileHeader {
    uint16_t format;
    uint16_t tracks;
    uint16_t division;
    size_t extension_offset;
    size_t extension_size;
} ProducerSmfFileHeader;

typedef struct ProducerSmfChunkView {
    char id[4];
    size_t payload_offset;
    size_t payload_size;
} ProducerSmfChunkView;

ProducerSmfContainerStatus producer_smf_validate_file_fields(uint16_t format, size_t tracks, uint16_t division);

/* On success the returned extension or payload is wholly inside bytes.
   Reading a chunk does not add padding to an odd payload length. */
ProducerSmfContainerStatus producer_smf_read_file_header(const uint8_t *bytes, size_t size,
    ProducerSmfFileHeader *header);
ProducerSmfContainerStatus producer_smf_read_chunk(const uint8_t *bytes, size_t size, size_t offset,
    ProducerSmfChunkView *chunk);

void producer_smf_write_file_fields(uint16_t format, uint16_t tracks, uint16_t division,
    uint8_t bytes[PRODUCER_SMF_FILE_FIELDS_BYTES]);
void producer_smf_write_chunk_header(const char id[4], uint32_t payload_size,
    uint8_t bytes[PRODUCER_SMF_CHUNK_HEADER_BYTES]);

#ifdef __cplusplus
}
#endif
