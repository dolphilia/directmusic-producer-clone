#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ProducerMusicValueHarmony {
    uint32_t key_scale;
    uint32_t chord;
    uint32_t scale;
    uint32_t inversions;
    uint8_t key_root;
    uint8_t chord_root;
    uint8_t scale_root;
    bool silent;
    bool has_subchord;
} ProducerMusicValueHarmony;

typedef struct ProducerMusicValueRange {
    uint8_t low;
    uint8_t high;
    bool respect_chord_inversions;
} ProducerMusicValueRange;

bool producer_music_value_supports_mode(uint8_t mode);

/* Supply the unique subchord selected for the note's level, if one exists.
   Results are written only on success. The previous encoding is optional. */
bool producer_music_value_to_pitch(uint16_t value, uint8_t mode,
    const ProducerMusicValueHarmony *harmony, ProducerMusicValueRange range, uint8_t *pitch);
bool producer_pitch_to_music_value(uint8_t pitch, uint8_t mode,
    const ProducerMusicValueHarmony *harmony, const uint16_t *previous, uint16_t *value);

#ifdef __cplusplus
}
#endif
