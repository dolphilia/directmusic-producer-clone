#include <producer/music/curve.h>
#include <producer/music/automation_curve.h>

namespace producer::music {
namespace {
ProducerMidiCurve midiCurve(const Curve& c) noexcept {
    const auto& controller=c.controller;
    return {c.time,c.duration,c.resetDuration,c.channel,
        {controller.type,controller.data,controller.parameter},c.start,c.end,c.reset,c.shape};
}
}
int controllerMinimum(Controller c) noexcept {return producer_controller_minimum(c.type);}
int controllerMaximum(Controller c) noexcept {return producer_controller_maximum(c.type);}
bool supportedController(Controller c) noexcept {
    return producer_controller_supported({c.type,c.data,c.parameter});
}
bool supportedCurve(const Curve& c) noexcept {
    const auto curve=midiCurve(c);
    return producer_midi_curve_supported(&curve);
}
double curveValue(const Curve& c,double fraction) noexcept {
    return producer_midi_curve_value(c.start,c.end,c.shape,fraction);
}
std::uint32_t curveSteps(const Curve& c) noexcept {
    return producer_midi_curve_steps(c.duration,c.shape);
}
CurveSample sampleCurve(const Curve& c,std::uint32_t step,std::uint32_t steps) noexcept {
    const auto curve=midiCurve(c);
    const auto sample=producer_midi_curve_sample(&curve,step,steps);
    return {sample.time,sample.value};
}
}
