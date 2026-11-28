#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { PRODUCER_SEQUENCE_EVENT_BYTES = 20, PRODUCER_SEQUENCE_CURVE_BYTES = 28 };

typedef enum {
    PRODUCER_SEQUENCE_OK,
    PRODUCER_SEQUENCE_TRUNCATED_FIELD,
    PRODUCER_SEQUENCE_UNSUPPORTED_STRIDE,
    PRODUCER_SEQUENCE_INVALID_NOTE,
    PRODUCER_SEQUENCE_INVALID_RELEASE_VELOCITY
} ProducerSequenceStatus;

typedef struct {
    int64_t time;
    int32_t logical_time, duration;
    uint32_t channel;
    int16_t offset;
    uint8_t status, data1, data2, release_velocity;
    bool sounding;
} ProducerSequenceEvent;

typedef struct {
    int64_t time;
    int32_t logical_time, duration, reset_duration;
    uint32_t channel;
    int16_t offset, start, end, reset;
    uint16_t parameter, merge;
    uint8_t type, shape, controller, flags;
} ProducerSequenceCurve;

ProducerSequenceStatus producer_sequence_stride(const uint8_t *payload, size_t size,
    size_t minimum, size_t *stride);

/* Record readers take a complete record after the payload's stride has been validated. */
bool producer_sequence_sounding(const uint8_t *record);
ProducerSequenceStatus producer_sequence_read_event(const uint8_t *record, size_t stride,
    ProducerSequenceEvent *event);
ProducerSequenceCurve producer_sequence_read_curve(const uint8_t *record, size_t stride);

/* Writes affect the defined fields only. Callers keep the record's original stride and tail. */
void producer_sequence_write_event(uint8_t *record, const ProducerSequenceEvent *event);
void producer_sequence_write_curve(uint8_t *record, size_t stride, const ProducerSequenceCurve *curve);
void producer_sequence_write_release_velocity(uint8_t *record, uint8_t velocity);
void producer_sequence_place_record(uint8_t *record, bool curve, int32_t logical_time, const uint32_t *channel);
void producer_sequence_write_patch_order(uint8_t *field, uint32_t order);
bool producer_sequence_read_patch_order(const uint8_t *field, size_t size, uint32_t *order);

#ifdef __cplusplus
}
#endif
