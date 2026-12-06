#ifndef RETAINED_UI_RESKIA_PAINTER_H
#define RETAINED_UI_RESKIA_PAINTER_H

#include "scene.h"

typedef struct ReskiaPainter ReskiaPainter;
typedef struct { const uint8_t *bytes; int width, height; size_t stride; } RasterImage;

ReskiaPainter *reskia_painter_create(void);
void reskia_painter_destroy(ReskiaPainter *painter);
bool reskia_painter_has_glyphs(const ReskiaPainter *painter, const char *text);
/* Pixels are premultiplied RGBA. They remain valid until the next render or destroy. */
bool reskia_painter_render(ReskiaPainter *painter, const UiFrame *frame, bool overlay,
                           int width, int height, float scale, RasterImage *image);

#endif
