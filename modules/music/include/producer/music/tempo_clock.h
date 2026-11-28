#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { PRODUCER_CLOCKS_PER_QUARTER = 768 };

typedef struct ProducerTempoPoint {
#ifdef __cplusplus
    int64_t time = 0;
    double bpm = 120.0;
#else
    int64_t time;
    double bpm;
#endif
} ProducerTempoPoint;

typedef enum ProducerTempoResult {
    PRODUCER_TEMPO_OK,
    PRODUCER_TEMPO_INVALID_SECONDS,
    PRODUCER_TEMPO_INVALID_RATE,
    PRODUCER_TEMPO_CAPACITY_EXCEEDED,
    PRODUCER_TEMPO_INVALID_MAP
} ProducerTempoResult;

/* The input map starts at tick zero and has strictly ordered points with
   finite, positive BPM. Integer outputs are written only on success. */
double producer_tempo_seconds(const ProducerTempoPoint *points, size_t count, int64_t tick);
ProducerTempoResult producer_tempo_tick(const ProducerTempoPoint *points, size_t count,
    double seconds, int64_t *tick);
ProducerTempoResult producer_tempo_frame(const ProducerTempoPoint *points, size_t count,
    int64_t tick, double sample_rate, int64_t *frame);
double producer_tempo_bpm_at(const ProducerTempoPoint *points, size_t count, int64_t tick);

#ifdef __cplusplus
}
#endif
