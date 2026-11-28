#include <producer/music/music_value.h>

#include <limits.h>
#include <stdlib.h>

static const uint32_t pattern_mask = 0xffffff;
static const ProducerMusicValueRange midi_range = {0, 127, false};

typedef struct RelativePitch {
    int root;
    int scale_root;
    uint32_t scale;
    uint32_t chord;
} RelativePitch;

static int positive_modulo(int value, int modulus)
{
    const int residue = value % modulus;
    return residue < 0 ? residue + modulus : residue;
}

static int interval(uint32_t pattern, unsigned degree)
{
    for (int step = 0; step < 24; ++step) {
        if (!(pattern & (UINT32_C(1) << step))) continue;
        if (degree == 0) return step;
        --degree;
    }
    return -1;
}

static bool scale_pitch(int pitch, unsigned degree, uint32_t pattern, int root, int *result)
{
    if (degree != 0) {
        pattern &= pattern_mask;
        if (!pattern) return false;
        if (pattern <= 0xfff) pattern |= pattern << 12;
        while (degree > 0) {
            ++pitch;
            const int step = positive_modulo(pitch - root, 24);
            if (pattern & (UINT32_C(1) << step)) --degree;
        }
    }
    *result = pitch;
    return true;
}

static uint8_t fold_octave(int pitch, ProducerMusicValueRange range)
{
    if (range.high > 127 || range.high - range.low < 12) range = midi_range;
    while (pitch < range.low) pitch += 12;
    while (pitch > range.high) pitch -= 12;
    return (uint8_t)pitch;
}

/* The caller supplies a nonzero mask. */
static unsigned first_set_bit(uint32_t pattern)
{
    unsigned step = 0;
    while (!(pattern & 1)) {
        pattern >>= 1;
        ++step;
    }
    return step;
}

static bool can_invert(int pitch, ProducerMusicValueRange range,
    const ProducerMusicValueHarmony *harmony)
{
    const uint32_t allowed = harmony->inversions & pattern_mask;
    if (!allowed) return false;
    uint32_t cuts = harmony->chord & (harmony->chord - 1);
    if (!cuts) return true;
    const bool down = pitch > range.high;
    const int pitch_class = positive_modulo(pitch - harmony->chord_root, 12);
    const int upper_root = range.high - positive_modulo(range.high - harmony->chord_root, 12);
    const int first = (int)first_set_bit(cuts);
    // The upper voicing keeps the first inversion's restriction in higher octaves.
    if (down && pitch >= upper_root + 12 && pitch_class > first) return true;

    unsigned previous = 0;
    for (; cuts; cuts &= cuts - 1) {
        const unsigned next = first_set_bit(cuts);
        if ((down ? pitch_class <= (int)next : pitch_class < (int)next) ||
            !(cuts & (cuts - 1))) {
            const uint32_t end = UINT32_C(1) << next;
            const uint32_t start = UINT32_C(1) << previous;
            const uint32_t interior = previous ? end - 2 * start : end - start;
            const uint32_t points = interior ? interior : end;
            return (allowed & (points | (points << 12))) != 0;
        }
        previous = next;
    }
    return true;
}

static bool relative_pitch(uint8_t mode, const ProducerMusicValueHarmony *harmony,
    RelativePitch *context)
{
    if (harmony->silent) return false;
    if (mode == 1) {
        if (harmony->key_root > 23) return false;
        *context = (RelativePitch){harmony->key_root, harmony->key_root, harmony->key_scale, 0};
        return true;
    }
    if (!harmony->has_subchord) return false;
    const bool key_based = (mode & 1) != 0;
    const int root = key_based ? harmony->key_root : harmony->chord_root;
    const int scale_root = key_based ? harmony->key_root : harmony->scale_root;
    if (root > 23 || (mode != 2 && scale_root > 23)) return false;
    *context = (RelativePitch){root, scale_root,
        key_based ? harmony->key_scale : harmony->scale, harmony->chord};
    return true;
}

static bool packed_mode(uint8_t mode)
{
    return mode == 5 || mode == 6 || mode == 9 || mode == 10 || mode == 13 || mode == 14;
}

bool producer_music_value_supports_mode(uint8_t mode)
{
    return mode <= 2 || packed_mode(mode);
}

static int signed_octave(uint16_t value)
{
    const int octave = value >> 12;
    return octave >= 14 ? octave - 16 : octave;
}

static bool packed_pitch(uint16_t value, uint8_t mode, RelativePitch context, int *result)
{
    int base = 12 * signed_octave(value) + context.root;
    const unsigned chord_degree = (value >> 8) & 15;
    const unsigned scale_degree = (value >> 4) & 15;
    const int accidental = value & 15;
    int pitch;
    bool found = false;
    if (mode & 8) {
        const int step = interval(context.chord, chord_degree);
        if (step >= 0)
            found = scale_pitch(base + step, mode == 9 ? 0 : scale_degree,
                context.scale, context.scale_root, &pitch);
        if (!found && !(mode & 4)) return false;
    }
    if (!found) {
        if (mode == 6 && (context.root - context.scale_root) % 12 != 0) {
            uint32_t scale = context.scale;
            if (scale <= 0xfff) scale |= scale << 12;
            const int step = positive_modulo(base - context.scale_root, 24);
            if (scale && !(scale & (UINT32_C(1) << step)))
                scale_pitch(base, 1, scale, context.scale_root, &base);
        }
        const unsigned degree = scale_degree + ((mode & 8) ? chord_degree : 0);
        if (!scale_pitch(base, degree, context.scale, context.scale_root, &pitch)) return false;
    }
    *result = pitch + (accidental >= 8 ? accidental - 16 : accidental);
    return true;
}

bool producer_music_value_to_pitch(uint16_t value, uint8_t mode,
    const ProducerMusicValueHarmony *harmony, ProducerMusicValueRange range, uint8_t *result)
{
    if (mode == 0) {
        if (value > 127) return false;
        *result = (uint8_t)value;
        return true;
    }
    RelativePitch context;
    if (!relative_pitch(mode, harmony, &context)) return false;
    if (mode <= 2) {
        if (value > 127) return false;
        *result = fold_octave(value + context.root % 12, range);
        return true;
    }
    int pitch;
    if (!packed_mode(mode) || !packed_pitch(value, mode, context, &pitch)) return false;
    if (range.respect_chord_inversions && (range.low != midi_range.low || range.high != midi_range.high) &&
        (pitch < range.low || pitch > range.high) && !can_invert(pitch, range, harmony))
        range = midi_range;
    *result = fold_octave(pitch, range);
    return true;
}

bool producer_pitch_to_music_value(uint8_t pitch, uint8_t mode,
    const ProducerMusicValueHarmony *harmony, const uint16_t *previous, uint16_t *result)
{
    if (pitch > 127) return false;
    uint8_t previous_pitch;
    if (previous && producer_music_value_to_pitch(*previous, mode, harmony, midi_range, &previous_pitch) &&
        previous_pitch == pitch) {
        *result = *previous;
        return true;
    }
    if (mode == 0) {
        *result = pitch;
        return true;
    }
    RelativePitch context;
    if (!relative_pitch(mode, harmony, &context)) return false;
    if (mode <= 2) {
        const int value = pitch - context.root % 12;
        if (value < 0) return false;
        *result = (uint16_t)value;
        return true;
    }
    if (!packed_mode(mode)) return false;
    if (previous) {
        int before;
        if (packed_pitch(*previous, mode, context, &before) && (pitch - before) % 12 == 0) {
            const int octave = signed_octave(*previous) + (pitch - before) / 12;
            if (octave >= -2 && octave < 14) {
                *result = (uint16_t)(((octave + 16) % 16 << 12) | (*previous & 0xfff));
                return true;
            }
        }
    }

    // Prefer chord or scale tones, then the smallest signed accidental.
    const unsigned chord_degrees = mode & 8 ? 16 : 1;
    const unsigned scale_degrees = mode == 9 ? 1 : 16;
    int score = INT_MAX;
    uint16_t best = 0;
    for (unsigned octave = 0; octave < 16; ++octave) {
        for (unsigned degree = 0; degree < chord_degrees; ++degree) {
            for (unsigned scale = 0; scale < scale_degrees; ++scale) {
                const uint16_t value = (uint16_t)((octave << 12) | (degree << 8) | (scale << 4));
                int base;
                if (!packed_pitch(value, mode, context, &base)) continue;
                const int accidental = pitch - base;
                if (accidental < -8 || accidental > 7) continue;
                const int cost = abs(accidental) * 1024 + (int)scale * 32 + (int)degree;
                if (cost < score) {
                    score = cost;
                    best = (uint16_t)(value | ((accidental + 16) % 16));
                }
                if (score == 0) {
                    *result = best;
                    return true;
                }
            }
        }
    }
    if (score == INT_MAX) return false;
    *result = best;
    return true;
}
