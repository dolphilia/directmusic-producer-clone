#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { PRODUCER_SMF_VLQ_MAX_BYTES = 4 };

typedef enum ProducerSmfVlqStatus {
    PRODUCER_SMF_VLQ_OK,
    PRODUCER_SMF_VLQ_TRUNCATED,
    PRODUCER_SMF_VLQ_TOO_LONG
} ProducerSmfVlqStatus;

/* On success, value and consumed describe the first field in bytes. */
ProducerSmfVlqStatus producer_smf_read_vlq(const uint8_t *bytes, size_t available,
    uint32_t *value, size_t *consumed);

/* Return the encoded length, or zero if value needs more than four bytes. */
size_t producer_smf_write_vlq(uint64_t value, uint8_t bytes[PRODUCER_SMF_VLQ_MAX_BYTES]);

#ifdef __cplusplus
}
#endif
