#include "ClassicWarningPaint.h"

#include <algorithm>
#include <cmath>

namespace desktop {
namespace {
constexpr float fileOutputTextSize = 11;
constexpr std::uint32_t bodyFill = 0xfffafafa;
constexpr std::uint32_t buttonStripFill = 0xffefefef;
}

void paintClassicMessageBox(sequence::Painter& painter, sequence::Rect bounds, std::string_view title,
                            std::string_view message, MessageBoxIcon icon, std::string_view warningArtwork,
                            std::span<const ClassicWarningButton> buttons) {
    using sequence::Font;
    using sequence::TextAlignment;
    constexpr auto ink = 0xff000000u;
    auto strip = bounds.bottom();
    for (const auto& button : buttons) strip = std::min(strip, button.bounds.y - 10);

    painter.fill(bounds, bodyFill);
    painter.fill({bounds.x, strip, bounds.width, bounds.bottom() - strip}, buttonStripFill);
    painter.fill({bounds.x, bounds.y, bounds.width, 1}, 0xffffffff);
    painter.fill({bounds.x, bounds.y, 1, bounds.height}, 0xffffffff);
    painter.fill({bounds.right() - 1, bounds.y + 1, 1, bounds.height - 1}, 0xff808080);
    painter.fill({bounds.x, bounds.bottom() - 1, bounds.width, 1}, 0xff808080);
    if (icon == MessageBoxIcon::warning) {
        painter.svg({bounds.x + 30, bounds.y + 29, 30, 28}, warningArtwork);
    } else if (icon != MessageBoxIcon::none) {
        const sequence::Rect symbol{bounds.x + 32, bounds.y + 29, 28, 28};
        painter.ellipse(symbol, 0xff003399);
        painter.text(symbol, icon == MessageBoxIcon::information ? "i" : "?", Font::captionBold, 20,
                     0xffffffff, TextAlignment::centre);
    }

    const bool hasIcon = icon != MessageBoxIcon::none;
    const auto textLeft = bounds.x + (hasIcon ? 81 : 20);
    const auto textWidth = bounds.right() - textLeft - 20;
    const auto alignment = hasIcon ? TextAlignment::left : TextAlignment::centre;
    constexpr auto titleSize = 18.0f;
    const auto titleHeight = std::max(titleSize,
        sequence::measureParagraphHeight(title, Font::captionBold, titleSize, textWidth));
    constexpr auto messageGap = 16.0f;
    constexpr auto minimumGap = 6.0f;
    const auto minimumTitleTop = bounds.y + 10;
    const auto bodyBottom = strip - 4;
    const auto availableMessageHeight = bodyBottom - minimumTitleTop - titleHeight - minimumGap;
    auto messageSize = 16.0f;
    auto messageHeight = sequence::measureParagraphHeight(message, Font::caption, messageSize, textWidth);
    while (messageHeight > availableMessageHeight && messageSize > 12.0f) {
        messageSize -= 1;
        messageHeight = sequence::measureParagraphHeight(message, Font::caption, messageSize, textWidth);
    }
    const auto titleTop = std::clamp(bodyBottom - titleHeight - messageGap - messageHeight,
                                     minimumTitleTop, bounds.y + 30);
    const auto gap = std::clamp(bodyBottom - titleTop - titleHeight - messageHeight, minimumGap, messageGap);
    const auto messageTop = titleTop + titleHeight + gap;
    painter.paragraph({textLeft, titleTop, textWidth, std::min(titleHeight, strip - titleTop)},
                      title, Font::captionBold, titleSize, ink, alignment);
    painter.paragraph({textLeft, messageTop, textWidth, strip - messageTop}, message, Font::caption, messageSize, ink, alignment);
    for (const auto& button : buttons) paintClassicButton(painter, button.bounds, button.state);
}

int fileOutputWarningMessageHeight(std::string_view text, float width) {
    return static_cast<int>(std::ceil(sequence::measureParagraphHeight(text, sequence::Font::caption,
                                                                       fileOutputTextSize, width))) + 2;
}

void paintFileOutputWarning(sequence::Painter& painter, const FileOutputWarningFace& warning,
                            std::string_view artwork) {
    const auto bounds = warning.bounds;
    const auto footer = bounds.bottom() - 42;
    const sequence::Rect body{bounds.x, bounds.y, bounds.width, footer - bounds.y};
    const auto bar = body.intersect(warning.scrollbar);
    if (bar.empty()) {
        painter.fill(body, bodyFill);
    } else {
        // Leave the scrollbar's independently presented view clear of the body surface.
        painter.fill({body.x, body.y, body.width, bar.y - body.y}, bodyFill);
        painter.fill({body.x, bar.bottom(), body.width, body.bottom() - bar.bottom()}, bodyFill);
        painter.fill({body.x, bar.y, bar.x - body.x, bar.height}, bodyFill);
        painter.fill({bar.right(), bar.y, body.right() - bar.right(), bar.height}, bodyFill);
    }
    painter.fill({bounds.x, footer, bounds.width, 42}, buttonStripFill);
    painter.svg({bounds.x + 22, bounds.y + 25, 30, 28}, artwork);
    painter.clip(warning.visibleText, [&] {
        painter.paragraph(warning.messageBounds, warning.message, sequence::Font::caption, fileOutputTextSize, 0xff000000);
    });
    paintClassicButton(painter, warning.ok.bounds, warning.ok.state);
}

void paintApplicationWarning(sequence::Painter& painter, const ApplicationWarningFace& warning,
                             std::string_view artwork) {
    using sequence::Font;
    constexpr float textSize = 11;
    const auto bounds = warning.bounds;
    painter.fill(bounds, warning.background);
    const auto footerHeight = warning.footerHeight;
    painter.fill({bounds.x, bounds.bottom() - footerHeight, bounds.width, footerHeight}, warning.footerColour);
    painter.svg(warning.iconBounds, artwork);

    const auto messageBounds = warning.messageBounds;
    const auto height = sequence::measureParagraphHeight(warning.message, Font::caption, textSize, messageBounds.width);
    auto textBounds = messageBounds;
    textBounds.y += std::max(0.0f, std::floor((messageBounds.height - height) * 0.5f));
    textBounds.height = messageBounds.bottom() - textBounds.y;
    painter.paragraph(textBounds, warning.message, Font::caption, textSize, 0xff000000);
    paintClassicButton(painter, warning.ok.bounds, warning.ok.state);
}

}
