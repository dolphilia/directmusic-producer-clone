#pragma once

#include "../sequence/SequenceRaster.h"

#include <string_view>

namespace desktop {

void paintFloatingPaletteFrame(sequence::Painter&, sequence::Rect bounds, sequence::Rect caption,
                               sequence::Rect title, std::string_view text, bool active);
void paintFloatingPaletteClose(sequence::Painter&, sequence::Rect bounds, std::string_view icon,
                               bool pressed, bool focused);

}
