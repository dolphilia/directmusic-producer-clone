#pragma once

#include "ClassicButtonPaint.h"

namespace desktop {

struct ClassicWarningButton {
    sequence::Rect bounds;
    ClassicButtonState state;
};

enum class MessageBoxIcon { none, warning, information, question };

void paintClassicMessageBox(sequence::Painter&, sequence::Rect bounds, std::string_view title,
                            std::string_view message, MessageBoxIcon, std::string_view warningArtwork,
                            std::span<const ClassicWarningButton> buttons);

struct FileOutputWarningFace {
    sequence::Rect bounds;
    sequence::Rect messageBounds;
    sequence::Rect visibleText;
    sequence::Rect scrollbar;
    std::string_view message;
    ClassicWarningButton ok;
};

int fileOutputWarningMessageHeight(std::string_view text, float width);
void paintFileOutputWarning(sequence::Painter&, const FileOutputWarningFace&, std::string_view artwork);

struct ApplicationWarningFace {
    sequence::Rect bounds;
    sequence::Rect messageBounds;
    sequence::Rect iconBounds;
    std::uint32_t background;
    std::string_view message;
    ClassicWarningButton ok;
    float footerHeight = 42;
    std::uint32_t footerColour = 0xffefefef;
};

void paintApplicationWarning(sequence::Painter&, const ApplicationWarningFace&, std::string_view artwork);

}
