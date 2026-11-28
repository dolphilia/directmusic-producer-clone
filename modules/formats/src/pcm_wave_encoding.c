#include <producer/formats/pcm_wave_encoding.h>
#include <producer/formats/riff_chunk.h>

#include <math.h>
#include <string.h>

static void write_u16le(uint8_t bytes[2], uint16_t value)
{
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8);
}

static void write_u32le(uint8_t bytes[4], uint32_t value)
{
    for (unsigned i = 0; i < 4; ++i)
        bytes[i] = (uint8_t)(value >> (8 * i));
}

void producer_pcm_wave_write_header(uint32_t sample_rate, uint32_t payload_bytes,
    uint8_t header[PRODUCER_PCM_WAVE_HEADER_BYTES])
{
    producer_riff_write_chunk_header(header, "RIFF", 36 + payload_bytes);
    memcpy(header + 8, "WAVE", 4);
    producer_riff_write_chunk_header(header + 12, "fmt ", 16);
    write_u16le(header + 20, 1);  // PCM
    write_u16le(header + 22, 2);  // Stereo
    write_u32le(header + 24, sample_rate);
    write_u32le(header + 28, sample_rate * PRODUCER_PCM_WAVE_FRAME_BYTES);
    write_u16le(header + 32, PRODUCER_PCM_WAVE_FRAME_BYTES);
    write_u16le(header + 34, 16); // Bits per sample
    producer_riff_write_chunk_header(header + 36, "data", payload_bytes);
}

static uint16_t quantize(float value)
{
    if (!isfinite(value)) return 0;
    const double maximum = 32767.0 / 32768;
    const double clipped = value < -1.0 ? -1.0 : (value > maximum ? maximum : value);
    return (uint16_t)lround(clipped * 32768);
}

void producer_pcm_wave_encode_stereo(const float *left, const float *right, size_t frames,
    uint8_t *output)
{
    for (size_t i = 0; i < frames; ++i) {
        write_u16le(output, quantize(left[i]));
        write_u16le(output + 2, quantize(right[i]));
        output += PRODUCER_PCM_WAVE_FRAME_BYTES;
    }
}
