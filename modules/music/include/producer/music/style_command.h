#pragma once

#include <producer/music/time.h>
#include <climits>

namespace producer::music {
enum class StyleCommand : std::uint8_t {groove,fill,intro,breakPattern,end,endAndIntro};

struct GrooveCommand {
    Tick time=0;
    StyleCommand type=StyleCommand::groove;
    std::uint8_t level=50,range=0,repeat=0;
};

struct CommandLane {
    std::uint32_t groups=1;
    std::vector<GrooveCommand> events;
};

struct PatternGroove {
    std::uint16_t embellishment=0;
    unsigned low=0,high=100;
};

inline std::uint16_t embellishmentFor(StyleCommand command) noexcept {
    switch(command) {
        case StyleCommand::fill:return 1;
        case StyleCommand::breakPattern:return 2;
        case StyleCommand::intro:return 4;
        case StyleCommand::end:return 8;
        case StyleCommand::endAndIntro:return 12;
        default:return 0;
    }
}

inline unsigned patternDistance(PatternGroove pattern,std::uint16_t requested,unsigned groove) noexcept {
    if(requested?(pattern.embellishment&requested)!=requested:pattern.embellishment!=0)return UINT_MAX;
    return groove<pattern.low?pattern.low-groove:groove>pattern.high?groove-pattern.high:0;
}
}
