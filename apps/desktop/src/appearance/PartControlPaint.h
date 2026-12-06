#pragma once

#include "ClassicButtonPaint.h"
#include "ScrollbarPaint.h"
#include "../sequence/SequenceView.h"
#include <cmath>

namespace desktop {

inline void paintControlDots(sequence::Painter& painter,sequence::Rect face,std::uint32_t ink) {
    for(float x=face.x;x<face.right();x+=2){
        painter.fill({x,face.y,1,1},ink);
        painter.fill({x,face.bottom()-1,1,1},ink);
    }
    for(float y=face.y+2;y<face.bottom()-1;y+=2){
        painter.fill({face.x,y,1,1},ink);
        painter.fill({face.right()-1,y,1,1},ink);
    }
}

inline void paintPartDisclosure(sequence::Painter& painter, sequence::Rect face,
                                bool expanded, bool down, bool focused) {
    const auto light=down?0xff787878u:0xffffffffu,dark=down?0xffffffffu:0xff777777u;
    painter.fill(face,down?0xffd9d9d9:0xffeeeeee);
    painter.fill({face.x,face.y,face.width,1},light);
    painter.fill({face.x,face.y,1,face.height},light);
    painter.fill({face.x,face.bottom()-1,face.width,1},dark);
    painter.fill({face.right()-1,face.y,1,face.height},dark);
    const auto inner=down?0xffe0e0e0u:0xffb3b3b3u;
    painter.fill({face.x+1,face.bottom()-2,face.width-2,1},inner);
    painter.fill({face.right()-2,face.y+1,1,face.height-2},inner);
    const auto shift=down?1.0f:0.0f;
    static const auto expand=desktop::sequence::bundledControlSvg("expand-track");
    static const auto collapse=desktop::sequence::bundledControlSvg("collapse-track");
    if(expanded)painter.svg({face.x+std::floor(face.width/2)-3+shift,face.bottom()-6+shift,7,2},collapse);
    else painter.svg({face.x+std::floor((face.width-11)/2)+shift,face.y+std::floor((face.height-10)/2)+shift,11,10},expand);
    if(focused)paintControlDots(painter,{face.x+2,face.y+2,face.width-4,face.height-4},0xffb3b3b3);
}

inline void paintVariationButton(sequence::Painter& painter, sequence::Rect face,
                                 std::string_view label, std::uint32_t ink, bool enabled,
                                 bool pattern, bool hasNotes, bool disabled, bool on,
                                 bool hovered, bool down, bool focused) {
    desktop::paintClassicButtonFace(painter,face,{{},10,enabled,hovered,down||on});
    const desktop::sequence::Rect inside{face.x+2,face.y+2,face.width-4,face.height-4};
    if(on&&enabled)painter.fill(inside,pattern?0xffa8a8a8:0xffa9bed7);
    const auto stipple=[&](sequence::Rect box,std::uint32_t dots){
        for(float y=box.y;y<box.bottom();++y)
            for(float x=box.x+(static_cast<int>(y-face.y)&1);x<box.right();x+=2)painter.fill({x,y,1,1},dots);
    };
    if(disabled)stipple(inside,on?0xff676767:0xff999999);
    auto number=face;
    if(pattern&&face.height>=28){
        number.height=std::floor(face.height/2);
        const desktop::sequence::Rect detail{face.x+2,number.bottom()+2,face.width-4,face.bottom()-number.bottom()-4};
        painter.fill(detail,0xffdedede);
        painter.fill({face.x+1,number.bottom(),face.width-2,1},0xff555555);
        if(hasNotes)stipple(detail,0xff555555);
    }
    if(down){++number.x;++number.y;}
    if (!enabled) ink=(ink&0x00ffffffu)|((static_cast<std::uint32_t>(std::round((ink>>24)*0.4))&0xffu)<<24);
    painter.text(number,label,sequence::Font::caption,10,ink,sequence::TextAlignment::centre);
    if(focused)paintControlDots(painter,inside,ink);
}

inline void paintZoomButton(sequence::Painter& painter, sequence::Rect bounds,
                            bool increase, bool enabled, bool hovered, bool pressed, bool scrollbar) {
    static const auto zoomIn = sequence::bundledControlSvg("zoom-in");
    static const auto zoomOut = sequence::bundledControlSvg("zoom-out");
    if (scrollbar) {
        paintScrollbarPart(painter,{bounds,hovered,pressed});
        static const auto grey=[](std::string icon) {
            for (auto at=icon.find("#000000"); at!=std::string::npos; at=icon.find("#000000",at+7))
                icon.replace(at,7,"#808080");
            return icon;
        };
        static const auto disabledIn=grey(zoomIn);
        static const auto disabledOut=grey(zoomOut);
        const auto shift=pressed?1.0f:0.0f;
        const auto& icon=increase?(enabled?zoomIn:disabledIn):(enabled?zoomOut:disabledOut);
        painter.svg({bounds.x+bounds.width/2-6+shift,bounds.y+bounds.height/2-6+shift,11,11},icon);
        return;
    }
    paintClassicButtonFace(painter,bounds,{{},11,enabled,hovered,pressed});
    const sequence::Rect artwork{bounds.x+bounds.width*0.5f-6,bounds.y+bounds.height*0.5f-6,12,12};
    painter.withOpacity(artwork,enabled?1.0f:0.5f,[&] { painter.svg(artwork,increase?zoomIn:zoomOut); });
}

} // namespace desktop
