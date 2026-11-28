#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ProducerMidiController {
    uint8_t type;
    uint8_t data;
    uint16_t parameter;
} ProducerMidiController;

typedef struct ProducerMidiCurve {
    int64_t time;
    int64_t duration;
    int64_t reset_duration;
    uint32_t channel;
    ProducerMidiController controller;
    int16_t start;
    int16_t end;
    int16_t reset;
    uint8_t shape;
} ProducerMidiCurve;

typedef struct ProducerMidiCurveSample {
    int64_t time;
    int value;
} ProducerMidiCurveSample;

enum { PRODUCER_CONTROLLER_MAX_MESSAGES = 4 };

typedef struct ProducerControllerMessage {
    uint8_t status;
    uint8_t data1;
    uint8_t data2;
} ProducerControllerMessage;

int producer_controller_minimum(uint8_t type);
int producer_controller_maximum(uint8_t type);
bool producer_controller_supported(ProducerMidiController controller);
bool producer_midi_curve_supported(const ProducerMidiCurve *curve);

/* Fractions below zero and above one are evaluated at the nearest endpoint. */
double producer_midi_curve_value(int16_t start, int16_t end, uint8_t shape, double fraction);

uint32_t producer_midi_curve_steps(int64_t duration, uint8_t shape);
/* Use a supported curve and sample step 0 through steps, inclusive. */
ProducerMidiCurveSample producer_midi_curve_sample(const ProducerMidiCurve *curve,
                                                  uint32_t step, uint32_t steps);

/* Encode one controller value into channel messages in transmission order. */
uint8_t producer_controller_messages(ProducerMidiController controller, int value,
                                     ProducerControllerMessage messages[PRODUCER_CONTROLLER_MAX_MESSAGES]);

enum {
    PRODUCER_PARAMETER_JUMP = 1,
    PRODUCER_PARAMETER_LINEAR = 2,
    PRODUCER_PARAMETER_SQUARE = 4,
    PRODUCER_PARAMETER_INVERSE_SQUARE = 8,
    PRODUCER_PARAMETER_SINE = 16
};

bool producer_parameter_shape_known(uint32_t shape);
double producer_parameter_value(float from, float to, uint32_t shape, double fraction);

#ifdef __cplusplus
}
#endif
