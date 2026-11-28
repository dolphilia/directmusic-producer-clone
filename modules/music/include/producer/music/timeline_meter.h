#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int64_t tick;
    uint8_t beats;
    uint8_t denominator;
    uint16_t grids;
    int64_t measure;
} ProducerMeterRegion;

typedef struct {
    int64_t measure;
    int beat;
    int64_t tick_in_beat;
    int64_t beat_length;
    int64_t measure_length;
    int64_t grid_length;
} ProducerMeterPosition;

typedef enum {
    PRODUCER_METER_GRID,
    PRODUCER_METER_BEAT,
    PRODUCER_METER_MEASURE
} ProducerMeterPulse;

/* Initialize measure numbers in a nonempty, sorted array starting at tick zero.
   The caller owns the regions. Only the measure fields are written. */
bool producer_meter_prepare(ProducerMeterRegion *regions, size_t count);

/* Queries take a prepared array. Boundaries include tick itself when it is on
   the requested pulse. A false return indicates a result outside tick range. */
ProducerMeterPosition producer_meter_position(const ProducerMeterRegion *regions, size_t count, int64_t tick);
bool producer_meter_boundary(const ProducerMeterRegion *regions, size_t count, int64_t tick,
                             ProducerMeterPulse pulse, bool at_or_after, int64_t *result);
bool producer_snap_fixed_grid(int64_t tick, int64_t grid, int64_t *result);

#ifdef __cplusplus
}
#endif
