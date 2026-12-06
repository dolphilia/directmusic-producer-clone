#include "ContainerFilesPaint.h"

namespace desktop {

void paintContainerFilesFace(sequence::Painter& painter, const ContainerFilesFace& face) {
    using sequence::Font;
    using sequence::TextAlignment;
    for (const auto rect : face.background) painter.fill(rect, 0xffededed);
    painter.outline(face.bounds, 0xff666666);
    painter.text(face.title.bounds, face.title.text, Font::captionBold, 16.5f, face.title.ink,
                 TextAlignment::centre, 1, true);
    for (const auto& label : face.labels)
        painter.text(label.bounds, label.text, Font::caption, 15, label.ink);
    painter.text(face.notice.bounds, face.notice.text, Font::caption, 15, face.notice.ink,
                 TextAlignment::left, 1, true);
    for (const auto& button : face.buttons) paintClassicButton(painter, button.bounds, button.state);
}

}
