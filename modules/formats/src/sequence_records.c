#include "sequence_records.h"

#include <string.h>

static const uint8_t release_tag[] = {'m', 'N', '1', ' '};
static const uint8_t order_tag[] = {'m', 'P', 'O', '1'};

static uint16_t read_u16(const uint8_t *bytes)
{
    return (uint16_t)(bytes[0] | (uint16_t)bytes[1] << 8);
}

static uint32_t read_u32(const uint8_t *bytes)
{
    return (uint32_t)read_u16(bytes) | (uint32_t)read_u16(bytes + 2) << 16;
}

static int16_t signed_16(uint16_t bits)
{
    return bits <= INT16_MAX ? (int16_t)bits : (int16_t)(-1 - (int32_t)(UINT16_MAX - bits));
}

static int32_t read_i32(const uint8_t *bytes)
{
    const uint32_t bits = read_u32(bytes);
    return bits <= INT32_MAX ? (int32_t)bits : -1 - (int32_t)(UINT32_MAX - bits);
}

static void write_u16(uint8_t *bytes, uint16_t value)
{
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8);
}

static void write_u32(uint8_t *bytes, uint32_t value)
{
    write_u16(bytes, (uint16_t)value);
    write_u16(bytes + 2, (uint16_t)(value >> 16));
}

ProducerSequenceStatus producer_sequence_stride(const uint8_t *payload, size_t size,
    size_t minimum, size_t *stride)
{
    if (size < 4)
        return PRODUCER_SEQUENCE_TRUNCATED_FIELD;
    const size_t width = read_u32(payload);
    if (width == 0 || width < minimum || width > 4096 || width % 4 || (size - 4) % width)
        return PRODUCER_SEQUENCE_UNSUPPORTED_STRIDE;
    *stride = width;
    return PRODUCER_SEQUENCE_OK;
}

bool producer_sequence_sounding(const uint8_t *record)
{
    return (record[14] & 0xf0) == 0x90 && record[16] != 0;
}

ProducerSequenceStatus producer_sequence_read_event(const uint8_t *record, size_t stride,
    ProducerSequenceEvent *event)
{
    const int32_t logical = read_i32(record);
    const int16_t offset = signed_16(read_u16(record + 12));
    ProducerSequenceEvent value = {
        .time = (int64_t)logical + offset,
        .logical_time = logical,
        .duration = read_i32(record + 4),
        .channel = read_u32(record + 8),
        .offset = offset,
        .status = record[14] & 0xf0,
        .data1 = record[15],
        .data2 = (record[14] & 0xe0) == 0xc0 ? 0 : record[16],
        .sounding = producer_sequence_sounding(record)
    };
    if (value.sounding) {
        if (value.duration <= 0 || value.data1 > 127 || value.data2 > 127)
            return PRODUCER_SEQUENCE_INVALID_NOTE;
        if (stride >= 28 && memcmp(record + 20, release_tag, sizeof release_tag) == 0)
            value.release_velocity = record[24];
        if (value.release_velocity > 127)
            return PRODUCER_SEQUENCE_INVALID_RELEASE_VELOCITY;
    }
    *event = value;
    return PRODUCER_SEQUENCE_OK;
}

ProducerSequenceCurve producer_sequence_read_curve(const uint8_t *record, size_t stride)
{
    const int32_t logical = read_i32(record);
    const int16_t offset = signed_16(read_u16(record + 16));
    const int bias = record[24] == 3 ? 8192 : 0;
    return (ProducerSequenceCurve){
        .time = (int64_t)logical + offset,
        .logical_time = logical,
        .duration = read_i32(record + 4),
        .reset_duration = read_i32(record + 8),
        .channel = read_u32(record + 12),
        .offset = offset,
        .start = signed_16((uint16_t)(read_u16(record + 18) - bias)),
        .end = signed_16((uint16_t)(read_u16(record + 20) - bias)),
        .reset = signed_16((uint16_t)(read_u16(record + 22) - bias)),
        .parameter = stride >= 32 ? read_u16(record + 28) : 0,
        .merge = stride >= 32 ? read_u16(record + 30) : 0,
        .type = record[24],
        .shape = record[25],
        .controller = record[26],
        .flags = record[27]
    };
}

void producer_sequence_write_event(uint8_t *record, const ProducerSequenceEvent *event)
{
    write_u32(record, (uint32_t)event->logical_time);
    write_u32(record + 4, (uint32_t)event->duration);
    write_u32(record + 8, event->channel);
    write_u16(record + 12, (uint16_t)event->offset);
    record[14] = event->status;
    record[15] = event->data1;
    record[16] = event->data2;
}

void producer_sequence_write_curve(uint8_t *record, size_t stride, const ProducerSequenceCurve *curve)
{
    const int bias = curve->type == 3 ? 8192 : 0;
    write_u32(record, (uint32_t)curve->logical_time);
    write_u32(record + 4, (uint32_t)curve->duration);
    write_u32(record + 8, (uint32_t)curve->reset_duration);
    write_u32(record + 12, curve->channel);
    write_u16(record + 16, (uint16_t)curve->offset);
    write_u16(record + 18, (uint16_t)(curve->start + bias));
    write_u16(record + 20, (uint16_t)(curve->end + bias));
    write_u16(record + 22, (uint16_t)(curve->reset + bias));
    record[24] = curve->type;
    record[25] = curve->shape;
    record[26] = curve->controller;
    record[27] = curve->flags;
    if (stride >= 32) {
        write_u16(record + 28, curve->parameter);
        write_u16(record + 30, curve->merge);
    }
}

void producer_sequence_write_release_velocity(uint8_t *record, uint8_t velocity)
{
    memcpy(record + 20, release_tag, sizeof release_tag);
    record[24] = velocity;
}

void producer_sequence_place_record(uint8_t *record, bool curve, int32_t logical_time, const uint32_t *channel)
{
    write_u32(record, (uint32_t)logical_time);
    if (channel)
        write_u32(record + (curve ? 12 : 8), *channel);
}

void producer_sequence_write_patch_order(uint8_t *field, uint32_t order)
{
    memcpy(field, order_tag, sizeof order_tag);
    write_u32(field + sizeof order_tag, order);
}

bool producer_sequence_read_patch_order(const uint8_t *field, size_t size, uint32_t *order)
{
    if (size < sizeof order_tag + 4 || memcmp(field, order_tag, sizeof order_tag))
        return false;
    *order = read_u32(field + sizeof order_tag);
    return true;
}
