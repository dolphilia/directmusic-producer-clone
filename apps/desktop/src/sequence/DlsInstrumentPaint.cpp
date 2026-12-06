#include "DlsInstrumentPaint.h"

namespace desktop::sequence {

void paintDlsKeyboard(Painter& painter,const DlsKeyboard& keyboard) {
    constexpr auto black = 0xff000000u;
    const auto area = keyboard.area;
    painter.fill(area,0xffffffffu);
    for (int layer = 1; layer <= 3; ++layer) {
        const float y = 32 - layer * 10;
        painter.text({0,y-3,29,10},std::to_string(layer),Font::caption,10,black,TextAlignment::right);
        constexpr float dash[]{2,2};
        const Point line[]{{area.x,y+8},{area.right(),y+8}};
        painter.stroke(line,1,0xff468e9eu,dash);
    }
    painter.text({0,31,29,11},"DLS1",Font::caption,10,black,TextAlignment::right);
    painter.fill({area.x,32,area.width,10},0xffffffabu);
    for (const auto& region : keyboard.regions) {
        const auto bounds = region.bounds;
        painter.fill(bounds,region.selected ? 0xffbdbdbdu : 0xffe5e5e5u);
        painter.outline(bounds,black);
        painter.text({bounds.x+2,bounds.y,bounds.width-4,bounds.height},region.name,Font::caption,8,black);
    }
    for (const auto separator : keyboard.separators) painter.fill(separator,0xff666666u);
    for (const auto& octave : keyboard.octaves)
        painter.text(octave.bounds,std::to_string(octave.number),Font::caption,9,0xff202383u);
    for (const auto key : keyboard.blackKeys) painter.fill(key,black);
    painter.outline(keyboard.keys,black);
}

void paintDlsEnvelope(Painter& painter,Rect content,const std::array<Point,5>& points) {
    painter.fill(content,0xffffffffu);
    const std::span line(points);
    painter.stroke(line.subspan(0,2),1,0xffff0000u);
    painter.fill({points[1].x-4,points[1].y-4,8,8},0xffff0000u);
    painter.stroke(line.subspan(1,2),1,0xff338455u);
    painter.stroke(line.subspan(2,2),1,0xff000000u);
    painter.stroke(line.subspan(3,2),1,0xff0000ffu);
    painter.fill({points[3].x-4,points[3].y-4,8,8},0xff0000ffu);
}

}
