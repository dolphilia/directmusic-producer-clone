#include <producer/formats/riff_chunk.h>

#include <string.h>

static bool needs_padding(uint32_t size)
{
    return (size & 1) != 0;
}

ProducerRiffChunkStatus producer_riff_chunk_bounds(const uint8_t *bytes, size_t offset,
    size_t container_end, ProducerRiffChunkBounds *bounds)
{
    if (offset > container_end || container_end - offset < 8)
        return PRODUCER_RIFF_CHUNK_SHORT_HEADER;

    const uint8_t *length = bytes + offset + 4;
    uint32_t size = 0;
    for (unsigned i = 0; i < 4; ++i)
        size |= (uint32_t)length[i] << (8 * i);

    const size_t begin = offset + 8;
    if (size > container_end - begin)
        return PRODUCER_RIFF_CHUNK_OUTSIDE_CONTAINER;

    const size_t stop = begin + size;
    *bounds = (ProducerRiffChunkBounds){.payload_begin = begin, .payload_end = stop, .next = stop};
    if (needs_padding(size)) {
        if (stop == container_end)
            bounds->missing_padding = true;
        else {
            bounds->padding = bytes[stop];
            ++bounds->next;
        }
    }
    return PRODUCER_RIFF_CHUNK_OK;
}

bool producer_riff_write_chunk_header(uint8_t header[8], const char id[4], uint32_t payload_size)
{
    memcpy(header, id, 4);
    for (unsigned i = 0; i < 4; ++i)
        header[4 + i] = (uint8_t)(payload_size >> (8 * i));
    return needs_padding(payload_size);
}
