#include <producer/formats/smf_container.h>

#include <string.h>

static uint32_t read_be(const uint8_t *bytes, size_t count)
{
    uint32_t value = 0;
    for (size_t i = 0; i < count; ++i) value = (value << 8) | bytes[i];
    return value;
}

static void write_be(uint8_t *bytes, size_t count, uint32_t value)
{
    while (count) {
        bytes[--count] = (uint8_t)value;
        value >>= 8;
    }
}

ProducerSmfContainerStatus producer_smf_validate_file_fields(uint16_t format, size_t tracks, uint16_t division)
{
    if (format > 2 || !tracks || tracks > 1024 || (format == 0 && tracks != 1))
        return PRODUCER_SMF_CONTAINER_FORMAT_TRACKS;
    if (division & 0x8000) {
        const unsigned fps = 256u - (division >> 8);
        if ((fps != 24 && fps != 25 && fps != 29 && fps != 30) || !(division & 0xff))
            return PRODUCER_SMF_CONTAINER_SMPTE;
    } else if (!division) {
        return PRODUCER_SMF_CONTAINER_ZERO_PPQ;
    }
    return PRODUCER_SMF_CONTAINER_OK;
}

ProducerSmfContainerStatus producer_smf_read_file_header(const uint8_t *bytes, size_t size,
    ProducerSmfFileHeader *header)
{
    if (size < 4) return PRODUCER_SMF_CONTAINER_OUT_OF_BOUNDS;
    if (memcmp(bytes, "MThd", 4) != 0) return PRODUCER_SMF_CONTAINER_MISSING_HEADER;
    if (size < PRODUCER_SMF_CHUNK_HEADER_BYTES) return PRODUCER_SMF_CONTAINER_TRUNCATED_LENGTH;
    const size_t length = read_be(bytes + 4, 4);
    if (length < PRODUCER_SMF_FILE_FIELDS_BYTES) return PRODUCER_SMF_CONTAINER_SHORT_HEADER;
    if (length > size - PRODUCER_SMF_CHUNK_HEADER_BYTES) return PRODUCER_SMF_CONTAINER_OUT_OF_BOUNDS;

    const uint8_t *fields = bytes + PRODUCER_SMF_CHUNK_HEADER_BYTES;
    const ProducerSmfFileHeader parsed = {
        .format = (uint16_t)read_be(fields, 2),
        .tracks = (uint16_t)read_be(fields + 2, 2),
        .division = (uint16_t)read_be(fields + 4, 2),
        .extension_offset = PRODUCER_SMF_CHUNK_HEADER_BYTES + PRODUCER_SMF_FILE_FIELDS_BYTES,
        .extension_size = length - PRODUCER_SMF_FILE_FIELDS_BYTES
    };
    const ProducerSmfContainerStatus status = producer_smf_validate_file_fields(parsed.format, parsed.tracks, parsed.division);
    if (status == PRODUCER_SMF_CONTAINER_OK) *header = parsed;
    return status;
}

ProducerSmfContainerStatus producer_smf_read_chunk(const uint8_t *bytes, size_t size, size_t offset,
    ProducerSmfChunkView *chunk)
{
    if (offset > size || size - offset < 4) return PRODUCER_SMF_CONTAINER_OUT_OF_BOUNDS;
    if (size - offset < PRODUCER_SMF_CHUNK_HEADER_BYTES) return PRODUCER_SMF_CONTAINER_TRUNCATED_LENGTH;
    const size_t payload_size = read_be(bytes + offset + 4, 4);
    const size_t payload_offset = offset + PRODUCER_SMF_CHUNK_HEADER_BYTES;
    if (payload_size > size - payload_offset) return PRODUCER_SMF_CONTAINER_OUT_OF_BOUNDS;

    memcpy(chunk->id, bytes + offset, 4);
    chunk->payload_offset = payload_offset;
    chunk->payload_size = payload_size;
    return PRODUCER_SMF_CONTAINER_OK;
}

void producer_smf_write_file_fields(uint16_t format, uint16_t tracks, uint16_t division,
    uint8_t bytes[PRODUCER_SMF_FILE_FIELDS_BYTES])
{
    write_be(bytes, 2, format);
    write_be(bytes + 2, 2, tracks);
    write_be(bytes + 4, 2, division);
}

void producer_smf_write_chunk_header(const char id[4], uint32_t payload_size,
    uint8_t bytes[PRODUCER_SMF_CHUNK_HEADER_BYTES])
{
    memcpy(bytes, id, 4);
    write_be(bytes + 4, 4, payload_size);
}
