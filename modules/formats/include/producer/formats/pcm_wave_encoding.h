#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    PRODUCER_PCM_WAVE_HEADER_BYTES = 44,
    PRODUCER_PCM_WAVE_FRAME_BYTES = 4
};

/* Write a 16-bit stereo PCM header for an already validated sample rate
   and a payload size that fits in the RIFF file. */
void producer_pcm_wave_write_header(uint32_t sample_rate, uint32_t payload_bytes,
    uint8_t header[PRODUCER_PCM_WAVE_HEADER_BYTES]);

/* Output frames * PRODUCER_PCM_WAVE_FRAME_BYTES bytes. Both channels
   contain frames samples and the output is separate from the inputs. */
void producer_pcm_wave_encode_stereo(const float *left, const float *right, size_t frames,
    uint8_t *output);

#ifdef __cplusplus
}
#endif
