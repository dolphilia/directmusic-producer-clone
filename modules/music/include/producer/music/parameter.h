#pragma once

#include <producer/music/time.h>
#include <array>
#include <string>

namespace producer::music {
enum class ParameterShape : std::uint32_t { jump=1,linear=2,square=4,inverseSquare=8,sine=16 };
struct ParameterCurve {
    Tick start=0,end=0;
    float from=1,to=1;
    ParameterShape shape=ParameterShape::linear;
    std::uint32_t flags=0;
    bool operator==(const ParameterCurve&) const=default;
};
bool knownParameterShape(ParameterShape) noexcept;
double parameterValue(const ParameterCurve&,double fraction) noexcept;

struct VelocityEnvelope {std::uint32_t groups;ParameterCurve curve;};
struct VelocityTool {
    std::vector<std::uint32_t> channels;
    float neutral=1;
    std::vector<VelocityEnvelope> envelopes;
};

struct InstrumentParameter {
    std::array<std::uint8_t,16> component;
    std::uint32_t id,channel;
    std::string name;
    bool operator==(const InstrumentParameter&) const=default;
};
struct InstrumentParameterLane {
    InstrumentParameter parameter;
    std::vector<ParameterCurve> curves;
};
}
