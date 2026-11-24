#include <producer/music/curve.h>
#include <algorithm>
#include <cmath>
#include <numbers>

namespace producer::music {
int controllerMinimum(Controller c) noexcept {return c.type==3?-8192:0;}
int controllerMaximum(Controller c) noexcept {return c.type==3?8191:c.type>=7?16383:127;}
bool supportedController(Controller c) noexcept {
    return c.type>=3&&c.type<=8&&c.data<=127&&!(c.parameter&0x8080)
        &&(c.type>=7||!c.parameter)&&(c.type==4||!c.data);
}
bool supportedCurve(const Curve& c) noexcept {
    if(c.time<INT32_MIN||c.time>INT32_MAX||c.duration<0||c.duration>INT32_MAX||(!c.duration&&c.shape!=1)||
        c.resetDuration<0||c.resetDuration>INT32_MAX||c.channel>=0xfffffffcu||c.shape>4||!supportedController(c.controller))return false;
    const auto low=controllerMinimum(c.controller),high=controllerMaximum(c.controller);
    return c.start>=low&&c.start<=high&&c.end>=low&&c.end<=high&&c.reset>=low&&c.reset<=high;
}
double curveValue(const Curve& c,double fraction) noexcept {
    const auto t=std::clamp(fraction,0.0,1.0);double f=t;
    switch(c.shape){case 1:f=1;break;case 2:f=t*t*t*t;break;case 3:f=1-std::pow(1-t,4);break;case 4:f=(1-std::cos(t*std::numbers::pi))/2;break;default:break;}
    return c.start+(c.end-c.start)*f;
}
}
