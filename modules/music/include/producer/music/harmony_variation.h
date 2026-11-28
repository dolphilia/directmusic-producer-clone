#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Classify the selected subchord for DirectMusic variation selection. */
uint32_t producer_chord_variation_flags(uint32_t key_scale, uint8_t key_root,
                                        uint32_t chord, uint8_t chord_root);

#ifdef __cplusplus
}
#endif
