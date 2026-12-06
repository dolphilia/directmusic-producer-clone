#include "PChannelFormPaint.h"

#include "PropertyFrame.h"

namespace desktop {

void paintPChannelForm(sequence::Painter& painter, const PChannelFormFace& form) {
    using sequence::Font;
    constexpr auto fill = 0xffefefefu;
    constexpr auto ink = 0xff000000u;
    const auto& frame = form.bounds;
    const auto& list = form.list;
    // The choice list and its scrollbar have dedicated surfaces in the remaining rectangle.
    painter.fill({0, 0, frame.width, list.y}, fill);
    painter.fill({0, list.y, list.x, list.height}, fill);
    painter.fill({list.right(), list.y, frame.width - list.right(), list.height}, fill);
    painter.fill({0, list.bottom(), frame.width, frame.height - list.bottom()}, fill);
    paintPropertyFrame(painter, form.group.bounds, form.group.text);
    for (const auto* caption : {&form.inputLabel, &form.listLabel})
        painter.text(caption->bounds, caption->text, Font::caption, 11, ink);

    const auto name = form.candidateName.bounds;
    if (!name.empty()) {
        painter.fill({name.x, name.y, name.width, 1}, 0xff737373);
        painter.fill({name.x, name.y, 1, name.height}, 0xff737373);
        painter.fill({name.x, name.bottom() - 1, name.width, 1}, 0xffffffff);
        painter.text({name.x + 4, name.y, name.width - 7, name.height}, form.candidateName.text,
                     Font::caption, 11, ink, sequence::TextAlignment::left, 1, true);
    }
    paintPropertySpin(painter, form.spins[0].bounds, true, form.spins[0].enabled, form.spins[0].pressed);
    paintPropertySpin(painter, form.spins[1].bounds, false, form.spins[1].enabled, form.spins[1].pressed);
    for (const auto& button : form.buttons) paintClassicButton(painter, button.bounds, button.state);
}

}
