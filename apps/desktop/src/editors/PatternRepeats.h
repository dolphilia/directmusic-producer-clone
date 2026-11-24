#pragma once

#include <algorithm>
#include <juce_gui_basics/juce_gui_basics.h>
#include <producer/music/time.h>

namespace desktop {

struct PatternRepeats {
    using Tick=producer::music::Tick;
    Tick patternLength,partLength,segmentEnd;

    // Each Pattern cycle restarts its Parts. A Part may repeat more than once
    // in that cycle, including a final partial repeat.
    template<class Draw>
    void visit(Tick grid,Tick at,Tick duration,Tick first,Tick last,Draw draw) const {
        if(patternLength<=0||partLength<=0||grid< -partLength||grid>=partLength)return;
        const auto earliest=std::max<Tick>(0,first-at-duration);
        const auto latest=last-at;
        for(auto cycle=earliest/patternLength*patternLength;cycle<=latest&&cycle<segmentEnd;cycle+=patternLength){
            const auto limit=std::min(cycle+patternLength,segmentEnd);
            const auto skip=std::max<Tick>(0,earliest-cycle);
            const auto firstBase=cycle+(skip+partLength-1)/partLength*partLength;
            for(auto base=firstBase==0?partLength:firstBase;
                base<=latest&&base<limit&&base+grid<limit&&base+at<limit;base+=partLength){
                if(base+at+duration>=0)draw(base,limit);
            }
        }
    }
};

void paintPatternRepeatBackground(juce::Graphics&,juce::Rectangle<float>);

}
