#include <producer/formats/smf_vlq.h>

ProducerSmfVlqStatus producer_smf_read_vlq(const uint8_t *bytes, size_t available,
    uint32_t *value, size_t *consumed)
{
    uint32_t decoded = 0;
    for (size_t i = 0; i < PRODUCER_SMF_VLQ_MAX_BYTES; ++i) {
        if (i == available) return PRODUCER_SMF_VLQ_TRUNCATED;
        const uint8_t byte = bytes[i];
        decoded = (decoded << 7) | (byte & 0x7f);
        if (!(byte & 0x80)) {
            *value = decoded;
            *consumed = i + 1;
            return PRODUCER_SMF_VLQ_OK;
        }
    }
    return PRODUCER_SMF_VLQ_TOO_LONG;
}

size_t producer_smf_write_vlq(uint64_t value, uint8_t bytes[PRODUCER_SMF_VLQ_MAX_BYTES])
{
    if (value > 0x0fffffff) return 0;

    size_t count = 1;
    for (uint64_t remaining = value >> 7; remaining; remaining >>= 7) ++count;
    for (size_t i = count; i > 0; --i) {
        const uint8_t continuation = i == count ? 0 : 0x80;
        bytes[i - 1] = (uint8_t)((value & 0x7f) | continuation);
        value >>= 7;
    }
    return count;
}
