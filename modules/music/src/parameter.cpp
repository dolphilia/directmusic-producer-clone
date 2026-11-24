#include <producer/music/parameter.h>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace producer::music {
bool knownParameterShape(ParameterShape shape) noexcept {
    switch(shape){
        case ParameterShape::jump:case ParameterShape::linear:case ParameterShape::square:
        case ParameterShape::inverseSquare:case ParameterShape::sine:return true;
    }
    return false;
}
double parameterValue(const ParameterCurve& curve,double fraction) noexcept {
    auto x=std::clamp(fraction,0.0,1.0);
    switch(curve.shape){
        case ParameterShape::jump:return curve.to;
        case ParameterShape::linear:break;
        case ParameterShape::square:x*=x;break;
        case ParameterShape::inverseSquare:x=std::sqrt(x);break;
        case ParameterShape::sine:x=(1-std::cos(std::numbers::pi*x))*.5;break;
    }
    return std::lerp(double(curve.from),double(curve.to),x);
}
}
