#include <producer/music/parameter.h>
#include <producer/music/automation_curve.h>

namespace producer::music {
static_assert(std::uint32_t(ParameterShape::jump)==PRODUCER_PARAMETER_JUMP&&
    std::uint32_t(ParameterShape::linear)==PRODUCER_PARAMETER_LINEAR&&
    std::uint32_t(ParameterShape::square)==PRODUCER_PARAMETER_SQUARE&&
    std::uint32_t(ParameterShape::inverseSquare)==PRODUCER_PARAMETER_INVERSE_SQUARE&&
    std::uint32_t(ParameterShape::sine)==PRODUCER_PARAMETER_SINE);

bool knownParameterShape(ParameterShape shape) noexcept {
    return producer_parameter_shape_known(std::uint32_t(shape));
}
double parameterValue(const ParameterCurve& curve,double fraction) noexcept {
    return producer_parameter_value(curve.from,curve.to,std::uint32_t(curve.shape),fraction);
}
}
