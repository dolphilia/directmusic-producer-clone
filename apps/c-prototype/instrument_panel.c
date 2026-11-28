#include "instrument_panel.h"
#include "macos_window.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const float row_height = 23;
static const char *const button_labels[instrument_action_count] = {
    "Scan", NULL, "Assign", "Remove", "Open Editor", "Done"
};

static bool hit(PrototypeRect rect, float x, float y)
{
    return x >= rect.x && y >= rect.y && x < rect.x + rect.width && y < rect.y + rect.height;
}

static void status_text(PrototypeInstrumentPanel *panel, const char *message)
{
    snprintf(panel->status, sizeof(panel->status), "%s", message);
    if (*message)
        fprintf(stderr, "Instruments: %s\n", panel->status);
}

bool prototype_instrument_poll(PrototypeInstrumentPanel *panel, ProducerPrototype *project)
{
    const char *host;
    bool pending;
    if (!prototype_plugin_status(project, &pending, &host)) {
        status_text(panel, prototype_error(project));
        panel->pending = false;
        return true;
    }
    if (!host)
        host = "";
    const bool changed = panel->pending != pending || strcmp(panel->host_status, host);
    panel->pending = pending;
    if (changed) {
        snprintf(panel->host_status, sizeof(panel->host_status), "%s", host);
        status_text(panel, panel->host_status);
    }
    return changed;
}

static PrototypeInstrument *read_rows(ProducerPrototype *project, bool installed, size_t *count)
{
    *count = 0;
    if (!prototype_plugin_instruments(project, installed, NULL, 0, count) || !*count)
        return NULL;
    PrototypeInstrument *items = calloc(*count, sizeof(*items));
    if (items && prototype_plugin_instruments(project, installed, items, *count, count))
        return items;
    free(items);
    *count = 0;
    return NULL;
}

static size_t last_offset(size_t total, size_t rows)
{
    return total > rows ? total - rows : 0;
}

static void draw_rows(PrototypeInstrumentPanel *panel, ProducerPrototype *project, PrototypePainter *painter,
                      reskia_canvas_t *canvas, bool installed)
{
    const PrototypeRect area = installed ? panel->installed_list : panel->assignment_list;
    size_t *count = installed ? &panel->choices : &panel->assignments;
    size_t *first = installed ? &panel->choice_offset : &panel->assignment_offset;
    PrototypeInstrument *items = read_rows(project, installed, count);
    const size_t max_offset = last_offset(*count, panel->visible_rows);
    if (*first > max_offset)
        *first = max_offset;
    prototype_painter_rect(painter, canvas, area, 0xfffafaf8);
    for (size_t i = *first; items && i < *count && i - *first < panel->visible_rows; ++i) {
        PrototypeRect row = {area.x, area.y + (float)(i - *first) * row_height, area.width, row_height};
        const bool selected = installed ? i == panel->choice : items[i].channel == panel->channel;
        if (selected)
            prototype_painter_rect(painter, canvas, row, 0xff244c86);
        char text[192];
        if (installed)
            snprintf(text, sizeof(text), "%s  (%s)", items[i].name, items[i].format);
        else
            snprintf(text, sizeof(text), "%" PRIu32 "  %s%s", items[i].channel + 1, items[i].name,
                items[i].ready ? "" : "  (Unavailable)");
        prototype_painter_label(painter, canvas, (PrototypeRect){row.x + 6, row.y + 3, row.width - 12, 19},
                                text, selected ? 0xffffffff : 0xff16171a);
    }
    free(items);
}

void prototype_instrument_draw(PrototypeInstrumentPanel *panel, ProducerPrototype *project,
                               PrototypePainter *painter, reskia_canvas_t *canvas, float width, float height)
{
    const float w = fminf(width - 20, 640);
    const float h = fminf(height - 55, 400);
    const float x = floorf((width - w) / 2);
    const float y = floorf((height - h) / 2) + 10;
    const PrototypeRect bounds = {x, y, w, h};
    prototype_painter_rect(painter, canvas, bounds, 0xff777e76);
    prototype_painter_rect(painter, canvas, (PrototypeRect){x + 1, y + 1, w - 2, h - 2}, 0xffe7e8e3);
    prototype_painter_label(painter, canvas, (PrototypeRect){x + 13, y + 9, w - 105, 22},
                            "Plug-in Instruments", 0xff16171a);
    panel->buttons[instrument_scan] = (PrototypeRect){x + w - 86, y + 5, 72, 24};

    const float list_width = floorf((w - 37) * 0.55f);
    panel->visible_rows = (size_t)floorf((h - 114) / row_height);
    const float list_height = (float)panel->visible_rows * row_height;
    panel->installed_list = (PrototypeRect){x + 13, y + 54, list_width, list_height};
    panel->assignment_list = (PrototypeRect){x + 24 + list_width, y + 54, w - list_width - 37, list_height};
    prototype_painter_label(painter, canvas, (PrototypeRect){x + 13, y + 33, list_width, 20},
                            "Installed instruments", 0xff16171a);
    prototype_painter_label(painter, canvas, (PrototypeRect){panel->assignment_list.x, y + 33, panel->assignment_list.width, 20},
                            "Assigned PChannels", 0xff16171a);
    draw_rows(panel, project, painter, canvas, true);
    draw_rows(panel, project, painter, canvas, false);

    const float button_y = y + h - 53;
    panel->buttons[instrument_channel] = (PrototypeRect){x + 13, button_y, 152, 25};
    panel->buttons[instrument_assign] = (PrototypeRect){x + 173, button_y, 68, 25};
    panel->buttons[instrument_remove] = (PrototypeRect){x + 249, button_y, 76, 25};
    panel->buttons[instrument_editor] = (PrototypeRect){x + 333, button_y, 98, 25};
    panel->buttons[instrument_done] = (PrototypeRect){x + w - 77, button_y, 64, 25};
    char channel[28];
    snprintf(channel, sizeof(channel), "PChannel %" PRIu32, panel->channel + 1);
    for (size_t i = 0; i < instrument_action_count; ++i) {
        const PrototypeRect button = panel->buttons[i];
        const bool enabled = !panel->pending || i == instrument_done || i == instrument_channel;
        prototype_painter_rect(painter, canvas, button, 0xfffafaf8);
        prototype_painter_label(painter, canvas,
            (PrototypeRect){button.x + 6, button.y + 4, button.width - 12, 20},
            i == instrument_channel ? channel : button_labels[i], enabled ? 0xff16171a : 0xff666961);
    }
    prototype_painter_label(painter, canvas, (PrototypeRect){x + 13, y + h - 22, w - 26, 20},
                            panel->status, 0xff16171a);
}

static void return_to_producer(void *window)
{
    glfwFocusWindow(window);
}

void prototype_instrument_click(PrototypeInstrumentPanel *panel, ProducerPrototype *project,
                                GLFWwindow *window, float x, float y)
{
    if (hit(panel->installed_list, x, y)) {
        const size_t index = panel->choice_offset + (size_t)((y - panel->installed_list.y) / row_height);
        if (index < panel->choices)
            panel->choice = index;
        return;
    }
    if (hit(panel->assignment_list, x, y)) {
        const size_t index = panel->assignment_offset + (size_t)((y - panel->assignment_list.y) / row_height);
        size_t count;
        PrototypeInstrument *items = read_rows(project, false, &count);
        if (items && index < count)
            panel->channel = items[index].channel;
        free(items);
        return;
    }
    size_t action = 0;
    while (action < instrument_action_count && !hit(panel->buttons[action], x, y))
        ++action;
    if (action == instrument_done) {
        panel->visible = false;
        return;
    }
    if (action == instrument_channel) {
        prototype_macos_choose_pchannel(window, &panel->channel);
        return;
    }
    if (action == instrument_action_count || panel->pending)
        return;
    bool ok;
    switch (action) {
    case instrument_scan:
        ok = prototype_plugin_scan(project);
        panel->choice = SIZE_MAX;
        panel->choice_offset = 0;
        break;
    case instrument_assign: ok = prototype_plugin_assign(project, panel->channel, panel->choice); break;
    case instrument_remove: ok = prototype_plugin_remove(project, panel->channel); break;
    case instrument_editor:
        ok = prototype_plugin_edit_with_focus(project, panel->channel, return_to_producer, window);
        break;
    default: return;
    }
    if (ok)
        prototype_instrument_poll(panel, project);
    else
        status_text(panel, prototype_error(project));
}

void prototype_instrument_scroll(PrototypeInstrumentPanel *panel, float x, float y, double delta)
{
    const bool installed = hit(panel->installed_list, x, y);
    if (!installed && !hit(panel->assignment_list, x, y))
        return;
    size_t *first = installed ? &panel->choice_offset : &panel->assignment_offset;
    const size_t total = installed ? panel->choices : panel->assignments;
    *first = (size_t)fmax(0, fmin((double)last_offset(total, panel->visible_rows), (double)*first - round(delta)));
}
