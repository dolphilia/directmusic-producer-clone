#pragma once

#include "../sequence/SequenceRaster.h"

namespace desktop {

struct SaveConfirmationButton {
    sequence::Rect bounds;
    std::string_view label;
    int mnemonic;
    bool pressed;
    bool preferred;
    bool focused;
    bool closesWindow;
};

struct SaveConfirmationFace {
    sequence::Rect bounds;
    sequence::Rect caption;
    sequence::Rect messageBounds;
    sequence::Rect warningBounds;
    std::string_view title;
    std::string_view message;
    std::span<const SaveConfirmationButton> buttons;
    SaveConfirmationButton closeButton;
};

int saveConfirmationMessageHeight(std::string_view, float width);
void paintSaveConfirmation(sequence::Painter&, const SaveConfirmationFace&, std::string_view warningSvg,
                           std::string_view closeSvg);

}
