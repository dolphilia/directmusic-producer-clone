#pragma once

#include "bridge.h"
#include "raster.h"

typedef struct GLFWwindow GLFWwindow;
typedef enum {
    instrument_scan, instrument_channel, instrument_assign, instrument_remove,
    instrument_editor, instrument_done, instrument_action_count
} PrototypeInstrumentAction;

typedef struct {
    bool visible, pending;
    uint32_t channel;
    size_t choice, choice_offset, assignment_offset;
    size_t choices, assignments, visible_rows;
    PrototypeRect installed_list, assignment_list, buttons[instrument_action_count];
    char status[256], host_status[256];
} PrototypeInstrumentPanel;

bool prototype_instrument_poll(PrototypeInstrumentPanel *panel, ProducerPrototype *project);
void prototype_instrument_draw(PrototypeInstrumentPanel *panel, ProducerPrototype *project,
                               PrototypePainter *painter, reskia_canvas_t *canvas, float width, float height);
void prototype_instrument_click(PrototypeInstrumentPanel *panel, ProducerPrototype *project,
                                GLFWwindow *window, float x, float y);
void prototype_instrument_scroll(PrototypeInstrumentPanel *panel, float x, float y, double delta);
