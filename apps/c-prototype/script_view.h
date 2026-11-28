#pragma once

#include "field_edit.h"
#include "raster.h"

typedef struct PrototypeScriptLine PrototypeScriptLine;

typedef struct {
    char *source;
    PrototypeScriptLine *lines;
    PrototypePainter *painter;
    size_t count, visible_first, visible_limit;
    float width, scroll_x, scroll_y;
    PrototypeRect body;
} PrototypeScriptView;

void prototype_script_view_dispose(PrototypeScriptView *view);
bool prototype_script_view_text(PrototypeScriptView *view, PrototypePainter *painter, const char *source);
void prototype_script_view_layout(PrototypeScriptView *view, PrototypeRect bounds);
void prototype_script_view_scroll(PrototypeScriptView *view, float dx, float dy);
void prototype_script_view_reveal(PrototypeScriptView *view, size_t offset);
PrototypeRect prototype_script_view_caret(PrototypeScriptView *view, size_t offset);
size_t prototype_script_view_hit(PrototypeScriptView *view, float x, float y);
PrototypeTextRange prototype_script_view_word(PrototypeScriptView *view, size_t index);
void prototype_script_view_draw(PrototypeScriptView *view, PrototypePainter *painter,
                                reskia_canvas_t *canvas, PrototypeRect bounds, const PrototypeFieldEdit *field);
