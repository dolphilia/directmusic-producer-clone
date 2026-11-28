#pragma once
#include <producer/music/time.h>

namespace producer::music {
struct Controller {
    std::uint8_t type = 4, data = 7;
    std::uint16_t parameter = 0;
    bool operator==(const Controller&) const = default;
};
struct Curve {
    Tick time = 0, duration = clocksPerQuarter, resetDuration = 0;
    std::uint32_t channel = 0;
    std::int16_t start = 100, end = 100, reset = 100, offset = 0;
    Controller controller;
    std::uint8_t shape = 0, flags = 0;
    std::uint16_t merge = 0;
    std::uint32_t groups = 1;
    bool resetOnCutOnly = false;
    bool milliseconds = false;
};
struct CurveSample {
    Tick time;
    int value;
};
bool supportedController(Controller) noexcept;
bool supportedCurve(const Curve&) noexcept;
int controllerMinimum(Controller) noexcept;
int controllerMaximum(Controller) noexcept;
double curveValue(const Curve&,double fraction) noexcept;
std::uint32_t curveSteps(const Curve&) noexcept;
CurveSample sampleCurve(const Curve&,std::uint32_t step,std::uint32_t steps) noexcept;
}
