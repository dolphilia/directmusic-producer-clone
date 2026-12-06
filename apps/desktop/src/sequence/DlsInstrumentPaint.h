#pragma once

#include "SequenceRaster.h"

#include <array>
#include <string>
#include <vector>

namespace desktop::sequence {

struct DlsRegionBar {
    Rect bounds;
    std::string name;
    bool selected;
};

struct DlsOctave {
    Rect bounds;
    int number;
};

struct DlsKeyboard {
    Rect area;
    Rect keys;
    std::vector<DlsRegionBar> regions;
    std::vector<Rect> separators;
    std::vector<Rect> blackKeys;
    std::vector<DlsOctave> octaves;
};

void paintDlsKeyboard(Painter& painter,const DlsKeyboard& keyboard);
void paintDlsEnvelope(Painter& painter,Rect content,const std::array<Point,5>& points);

}
