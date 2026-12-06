#include "RetainedClassicCheckbox.h"

#include <uicomponents/classic.h>

#include <vector>

namespace desktop {
namespace {

sequence::Rect rect(UicRect bounds) {
    return {bounds.x, bounds.y, bounds.width, bounds.height};
}

void paintCommand(void* target, const UicDrawCommand* command) {
    auto& painter = *static_cast<sequence::Painter*>(target);
    const auto bounds = rect(command->bounds);
    painter.clip(rect(command->clip), [&] {
        switch (command->kind) {
            case UIC_FILL_RECT:
                painter.fill(bounds, command->color);
                break;
            case UIC_TEXT:
                painter.text(bounds, command->text, sequence::Font::caption, command->font_size, command->color);
                break;
            case UIC_STROKE_POLYLINE: {
                std::vector<sequence::Point> points;
                points.reserve(command->point_count);
                for (std::size_t i = 0; i < command->point_count; ++i)
                    points.push_back({command->points[i].x, command->points[i].y});
                painter.stroke(points, command->line_width, command->color);
                break;
            }
            default:
                break;
        }
    });
}

}

RetainedClassicCheckbox::RetainedClassicCheckbox(sequence::Rect bounds, const char* caption, bool checked)
    : ui_(uic_create(bounds.right(), bounds.bottom()), uic_destroy) {
    if (ui_)
        id_ = uic_checkbox(ui_.get(), {.bounds = {bounds.x, bounds.y, bounds.width, bounds.height},
            .label = caption}, checked, nullptr, nullptr);
}

void RetainedClassicCheckbox::setBounds(sequence::Rect bounds) {
    if (!available()) return;
    uic_resize(ui_.get(), bounds.right(), bounds.bottom());
    uic_set_bounds(ui_.get(), id_, {bounds.x, bounds.y, bounds.width, bounds.height});
}

void RetainedClassicCheckbox::setVisible(bool visible) {
    if (available()) uic_set_visible(ui_.get(), id_, visible);
}

std::optional<bool> RetainedClassicCheckbox::toggle() {
    bool checked = false;
    if (!available() || !uic_activate(ui_.get(), id_) || !uic_checkbox_get(ui_.get(), id_, &checked))
        return std::nullopt;
    return checked;
}

bool RetainedClassicCheckbox::paint(sequence::Painter& painter, float textHeight, bool enabled, bool pressed,
                                   bool focused) const {
    UicWidgetInfo info{};
    if (!available() || !uic_widget_info(ui_.get(), id_, &info)) return false;
    info.entry.enabled = enabled;
    info.entry.pressed = pressed;
    info.entry.focused = focused;
    const auto width = info.entry.label ? painter.textWidth(info.entry.label, sequence::Font::caption, textHeight) : 0;
    const UicPainter target{.data = &painter, .draw = paintCommand};
    uic_classic_paint_checkbox(&info, textHeight, width, &target);
    return true;
}

}
