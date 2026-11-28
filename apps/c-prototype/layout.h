#pragma once

#include "raster.h"

typedef struct Clay_Context Clay_Context;

typedef struct {
    void *memory;
    Clay_Context *context;
} PrototypeLayout;

typedef struct {
    PrototypeRect tree, splitter, documents, properties, status;
} PrototypeLayoutRects;

bool prototype_layout_init(PrototypeLayout *layout);
void prototype_layout_dispose(PrototypeLayout *layout);
PrototypeLayoutRects prototype_layout_arrange(const PrototypeLayout *layout,
    float width, float height, float tree_width, const float *button_widths,
    size_t button_count, PrototypeRect *buttons);
