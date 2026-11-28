#include <producer/music/automation_curve.h>

#include <math.h>

static const double pi = 0x1.921fb54442d18p+1;

int producer_controller_minimum(uint8_t type)
{
    return type == 3 ? -8192 : 0;
}

int producer_controller_maximum(uint8_t type)
{
    if (type == 3) return 8191;
    return type >= 7 ? 16383 : 127;
}

bool producer_controller_supported(ProducerMidiController controller)
{
    return controller.type >= 3 && controller.type <= 8 && controller.data <= 127 &&
        !(controller.parameter & 0x8080) && (controller.type >= 7 || !controller.parameter) &&
        (controller.type == 4 || !controller.data);
}

bool producer_midi_curve_supported(const ProducerMidiCurve *curve)
{
    if (curve->time < INT32_MIN || curve->time > INT32_MAX || curve->duration < 0 ||
        curve->duration > INT32_MAX || (!curve->duration && curve->shape != 1) ||
        curve->reset_duration < 0 || curve->reset_duration > INT32_MAX ||
        curve->channel >= UINT32_C(0xfffffffc) || curve->shape > 4 ||
        !producer_controller_supported(curve->controller)) return false;

    const int low = producer_controller_minimum(curve->controller.type);
    const int high = producer_controller_maximum(curve->controller.type);
    return curve->start >= low && curve->start <= high && curve->end >= low &&
        curve->end <= high && curve->reset >= low && curve->reset <= high;
}

static double clamp_fraction(double fraction)
{
    if (fraction < 0) return 0;
    return fraction > 1 ? 1 : fraction;
}

double producer_midi_curve_value(int16_t start, int16_t end, uint8_t shape, double fraction)
{
    const double t = clamp_fraction(fraction);
    double position = t;
    switch (shape) {
        case 1: position = 1; break;
        case 2: position = t * t * t * t; break;
        case 3: position = 1 - pow(1 - t, 4); break;
        case 4: position = (1 - cos(t * pi)) / 2; break;
        default: break;
    }
    return start + (end - start) * position;
}

uint32_t producer_midi_curve_steps(int64_t duration, uint8_t shape)
{
    if (shape == 1) return 0;
    const int64_t steps = duration / 4;
    if (steps < 1) return 1;
    return steps > 65536 ? 65536 : (uint32_t)steps;
}

ProducerMidiCurveSample producer_midi_curve_sample(const ProducerMidiCurve *curve,
                                                  uint32_t step, uint32_t steps)
{
    int64_t time = curve->time;
    double fraction = 1;
    if (steps) {
        time += curve->duration / steps * step + (curve->duration % steps * step) / steps;
        fraction = (double)step / steps;
    }
    const double value = producer_midi_curve_value(curve->start, curve->end, curve->shape, fraction);
    return (ProducerMidiCurveSample){time, (int)lround(value)};
}

uint8_t producer_controller_messages(ProducerMidiController controller, int value,
                                     ProducerControllerMessage messages[PRODUCER_CONTROLLER_MAX_MESSAGES])
{
    const unsigned bits = (unsigned)value;
    switch (controller.type) {
        case 3: {
            const unsigned bend = bits + 8192;
            messages[0] = (ProducerControllerMessage){0xe0, (uint8_t)(bend & 127), (uint8_t)(bend >> 7)};
            return 1;
        }
        case 4:
            messages[0] = (ProducerControllerMessage){0xb0, controller.data, (uint8_t)bits};
            return 1;
        case 5:
            messages[0] = (ProducerControllerMessage){0xd0, (uint8_t)bits, 0};
            return 1;
        case 6:
            messages[0] = (ProducerControllerMessage){0xa0, controller.data, (uint8_t)bits};
            return 1;
        case 7:
        case 8: {
            const uint8_t selector = controller.type == 7 ? 101 : 99;
            messages[0] = (ProducerControllerMessage){0xb0, selector, (uint8_t)(controller.parameter >> 8)};
            messages[1] = (ProducerControllerMessage){0xb0, (uint8_t)(selector - 1),
                                                      (uint8_t)(controller.parameter & 127)};
            messages[2] = (ProducerControllerMessage){0xb0, 6, (uint8_t)(bits >> 7)};
            messages[3] = (ProducerControllerMessage){0xb0, 38, (uint8_t)(bits & 127)};
            return 4;
        }
        default:
            return 0;
    }
}

bool producer_parameter_shape_known(uint32_t shape)
{
    switch (shape) {
        case PRODUCER_PARAMETER_JUMP:
        case PRODUCER_PARAMETER_LINEAR:
        case PRODUCER_PARAMETER_SQUARE:
        case PRODUCER_PARAMETER_INVERSE_SQUARE:
        case PRODUCER_PARAMETER_SINE:
            return true;
        default:
            return false;
    }
}

static double interpolate_parameter(double from, double to, double fraction)
{
    /* Weighted endpoints preserve the crossing through zero used by the
       original interpolation. Bound same-sign results at the destination. */
    if ((from <= 0 && to >= 0) || (from >= 0 && to <= 0))
        return fraction * to + (1 - fraction) * from;
    if (fraction == 1) return to;
    const double value = from + fraction * (to - from);
    if (to > from) return value < to ? value : to;
    return to < value ? value : to;
}

double producer_parameter_value(float from, float to, uint32_t shape, double fraction)
{
    double position = clamp_fraction(fraction);
    switch (shape) {
        case PRODUCER_PARAMETER_JUMP: return to;
        case PRODUCER_PARAMETER_SQUARE: position *= position; break;
        case PRODUCER_PARAMETER_INVERSE_SQUARE: position = sqrt(position); break;
        case PRODUCER_PARAMETER_SINE: position = (1 - cos(pi * position)) * .5; break;
        default: break;
    }
    return interpolate_parameter(from, to, position);
}
