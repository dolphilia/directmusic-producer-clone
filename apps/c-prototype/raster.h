#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct reskia_canvas_t reskia_canvas_t;
typedef struct PrototypePainter PrototypePainter;
typedef struct reskia_paragraph_t PrototypeTextLine;

typedef struct {
    float x, y, width, height;
} PrototypeRect;

typedef struct {
    int width, height;
    size_t row_bytes;
    uint8_t *pixels;
    int surface;
} PrototypeRaster;

bool prototype_raster_resize(PrototypeRaster *raster, int width, int height);
void prototype_raster_dispose(PrototypeRaster *raster);
reskia_canvas_t *prototype_raster_canvas(const PrototypeRaster *raster);

PrototypePainter *prototype_painter_create(void);
void prototype_painter_destroy(PrototypePainter *painter);
float prototype_painter_label_width(PrototypePainter *painter, const char *text);
PrototypeTextLine *prototype_painter_source_line(PrototypePainter *painter, const char *text, size_t length);
void prototype_text_line_destroy(PrototypeTextLine *line);
float prototype_text_line_width(PrototypeTextLine *line);
size_t prototype_text_line_hit(PrototypeTextLine *line, float x);
float prototype_text_line_caret(PrototypeTextLine *line, size_t utf16_index, size_t next_utf16_index);
void prototype_text_line_draw(PrototypeTextLine *line, reskia_canvas_t *canvas, float x, float y);
void prototype_painter_label(PrototypePainter *painter, reskia_canvas_t *canvas,
                             PrototypeRect bounds, const char *text, uint32_t color);
void prototype_painter_rect(PrototypePainter *painter, reskia_canvas_t *canvas,
                            PrototypeRect bounds, uint32_t color);
void prototype_painter_line(PrototypePainter *painter, reskia_canvas_t *canvas,
                            float x, float y, float end_x, float end_y, uint32_t color);
void prototype_painter_preview(PrototypePainter *painter, reskia_canvas_t *canvas, float x, float y);
