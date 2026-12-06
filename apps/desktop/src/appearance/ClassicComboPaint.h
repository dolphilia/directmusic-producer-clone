#pragma once

#include "BeatDivisionPaint.h"
#include "../sequence/SequenceRaster.h"

#include <optional>
#include <string>

namespace desktop {

struct ClassicComboState {
    std::string caption;
    float textHeight = 11;
    std::uint32_t background = 0xffffffff;
    std::uint32_t arrowInk = 0xff000000;
    std::uint32_t selection = 0xff0066b8;
    bool enabled = true;
    bool pressed = false;
    bool focused = false;
    bool popupOpen = false;
    bool placeholder = false;
    std::optional<BeatDivision> beatDivision = std::nullopt;
    bool highlightFocusedValue = true;
    float textInset = 1;
    std::optional<std::uint32_t> captionInk = std::nullopt;
    bool operator==(const ClassicComboState&) const = default;
};

void paintClassicCombo(sequence::Painter&, sequence::Rect, const ClassicComboState&);
void paintClassicFocusDots(sequence::Painter&, sequence::Rect, std::uint32_t ink);

}
