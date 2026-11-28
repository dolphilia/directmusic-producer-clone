#include <producer/music/harmony_variation.h>

#include <stdbool.h>

static uint32_t pitch_classes(uint32_t pattern)
{
    return (pattern | (pattern >> 12)) & 0xfffu;
}

static unsigned tone_count(uint32_t pitches)
{
    unsigned count = 0;
    for (; pitches; pitches &= pitches - 1)
        ++count;
    return count;
}

uint32_t producer_chord_variation_flags(uint32_t key_scale, uint8_t key_root,
                                        uint32_t chord, uint8_t chord_root)
{
    uint32_t scale = pitch_classes(key_scale);
    if (tone_count(scale) != 7)
        scale = 0xab5u;

    const unsigned relative = (chord_root + 24u - key_root % 12u) % 12u;
    unsigned degree_root = relative;
    uint32_t position = 0x00200000u;
    if (!(scale & (1u << relative))) {
        const unsigned lower = (relative + 11u) % 12u;
        if (scale & (1u << lower)) {
            degree_root = lower;
            position = 0x00800000u;
        } else {
            degree_root = (relative + 1u) % 12u;
            position = 0x00400000u;
        }
    }
    unsigned degree = tone_count(scale & ((1u << degree_root) - 1u));
    if (degree > 6)
        degree = 6;
    const uint32_t tones = pitch_classes(chord);
    const bool major = (tones & 0x90u) == 0x90u && !(tones & 8u);
    const bool minor = (tones & 0x88u) == 0x88u && !(tones & 16u);
    const uint32_t function = 1u << (degree + (major ? 0 : minor ? 7 : 14));
    const unsigned count = tone_count(tones);
    const uint32_t complexity = count <= 3 ? 0x01000000u : count == 4 ? 0x02000000u : 0x04000000u;
    return function | position | complexity;
}
