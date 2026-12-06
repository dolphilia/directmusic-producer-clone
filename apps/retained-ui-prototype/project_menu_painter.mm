#include "project_menu_painter.h"
#include "scene.h"
#include "../desktop/src/sequence/SequenceRaster.h"

#include <cmath>
#include <new>

using desktop::sequence::Font;
using desktop::sequence::Painter;
using desktop::sequence::Raster;
using desktop::sequence::measureText;

struct ProjectMenuPainter { Raster raster; };

ProjectMenuPainter *project_menu_painter_create(void) { return new (std::nothrow) ProjectMenuPainter; }
void project_menu_painter_destroy(ProjectMenuPainter *painter) { delete painter; }

float project_menu_measure(const char *text, float height) { return measureText(text, Font::caption, height); }

static desktop::sequence::Rect rect(UiRect source) {
    return {source.x, source.y, source.width, source.height};
}

/* Compact popup geometry and ink from ClassicChoicePopup_mac.mm.
   Reskia text and stroke are shared with the product via SequenceRaster. */
static void paint_row(Painter& painter, const UiEntry& entry, bool selected) {
    const auto bounds = rect(entry.bounds);
    if (entry.role == UI_MENU) {
        painter.fill(bounds, 0xffa0a0a0);
        painter.fill({bounds.x + 1, bounds.y + 1, bounds.width - 2, bounds.height - 2}, 0xffffffff);
        return;
    }
    const float mid = bounds.y + std::floor(bounds.height / 2);
    if (entry.role == UI_MENU_SEPARATOR) {
        painter.fill({bounds.x + 3, mid, bounds.width - 6, 1}, 0xffa0a0a0);
        return;
    }
    if (selected) painter.fill(bounds, 0xff2d91e8);
    const auto ink = entry.enabled ? (selected ? 0xffffffff : 0xff000000) : 0xff808080;
    if (entry.checked) {
        const auto x = bounds.x + 4;
        const desktop::sequence::Point check[]{{x, mid}, {x + 2, mid + 3}, {x + 7, mid - 3}};
        painter.stroke(check, 1.25f, ink);
    }
    if (entry.opens_menu) {
        const auto x = bounds.right() - 9;
        const desktop::sequence::Point arrow[]{{x, mid - 4}, {x + 4, mid}, {x, mid + 4}};
        painter.fillPolygon(arrow, ink);
    }
    if (entry.text)
        painter.text({bounds.x + 18, bounds.y, bounds.width - 32, bounds.height}, entry.text,
            Font::caption, scene_project_menu_text_height(entry.text), ink);
}

CGImageRef project_menu_image(ProjectMenuPainter *painter, const UiFrame *frame, UiRect region, double scale) {
    const auto bounds = rect(region);
    if (!painter->raster.update(static_cast<int>(std::ceil(region.width)), static_cast<int>(std::ceil(region.height)),
            scale, {0, 0, region.width, region.height}, [&](Painter& output) {
        UiId submenuTrigger[UI_POPUP_LIMIT + 1]{};
        UiId hovered[UI_POPUP_LIMIT + 1]{};
        for (size_t i = 0; i < frame->count; ++i) {
            const auto& entry = frame->entries[i];
            if (entry.layer > 1 && entry.role == UI_MENU) submenuTrigger[entry.layer - 1] = entry.parent;
            if (entry.layer && entry.hovered) hovered[entry.layer] = entry.id;
        }
        for (size_t i = 0; i < frame->count; ++i) {
            UiEntry entry = frame->entries[i];
            if (!entry.layer || rect(entry.clip).intersect(bounds).empty()) continue;
            entry.bounds.x -= region.x;
            entry.bounds.y -= region.y;
            entry.clip.x -= region.x;
            entry.clip.y -= region.y;
            const UiId selectedItem = hovered[entry.layer] ? hovered[entry.layer] : submenuTrigger[entry.layer];
            output.clip(rect(entry.clip), [&] { paint_row(output, entry, selectedItem ? entry.id == selectedItem : entry.focused); });
        }
    })) return nullptr;
    return painter->raster.copyImage({0, 0, region.width, region.height});
}
