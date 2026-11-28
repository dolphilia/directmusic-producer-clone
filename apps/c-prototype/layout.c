#include "layout.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define CLAY_IMPLEMENTATION
#include <clay.h>

enum { toolbar_padding = 6, button_gap = 5, button_height = 27 };

static void layout_error(Clay_ErrorData error)
{
    fprintf(stderr, "Clay layout: %.*s\n", (int)error.errorText.length, error.errorText.chars);
}

bool prototype_layout_init(PrototypeLayout *layout)
{
    const size_t size = Clay_MinMemorySize();
    layout->memory = malloc(size);
    if (!layout->memory)
        return false;
    layout->context = Clay_Initialize(Clay_CreateArenaWithCapacityAndMemory(size, layout->memory),
                                      (Clay_Dimensions){0, 0}, (Clay_ErrorHandler){layout_error, NULL});
    if (layout->context)
        return true;
    prototype_layout_dispose(layout);
    return false;
}

void prototype_layout_dispose(PrototypeLayout *layout)
{
    if (layout->context && Clay_GetCurrentContext() == layout->context)
        Clay_SetCurrentContext(NULL);
    free(layout->memory);
    *layout = (PrototypeLayout){0};
}

static PrototypeRect element_rect(Clay_ElementId id)
{
    const Clay_BoundingBox box = Clay_GetElementData(id).boundingBox;
    return (PrototypeRect){box.x, box.y, box.width, box.height};
}

PrototypeLayoutRects prototype_layout_arrange(const PrototypeLayout *layout,
    float width, float height, float tree_width, const float *button_widths,
    size_t button_count, PrototypeRect *buttons)
{
    const float row_width = width - 2 * toolbar_padding;
    // Keep the splitter aligned to the same logical pixels while dragging.
    const float tree = roundf(fminf(tree_width, width - 365));
    Clay_SetCurrentContext(layout->context);
    Clay_SetLayoutDimensions((Clay_Dimensions){width, height});
    Clay_BeginLayout();
    CLAY({.layout = {
        .sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0)},
        .layoutDirection = CLAY_TOP_TO_BOTTOM
    }}) {
        CLAY({.layout = {
            .sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)},
            .padding = CLAY_PADDING_ALL(toolbar_padding),
            .childGap = button_gap,
            .layoutDirection = CLAY_TOP_TO_BOTTOM
        }}) {
            for (size_t first = 0; first < button_count;) {
                size_t end = first + 1;
                float used = button_widths[first];
                while (end < button_count && used + button_gap + button_widths[end] <= row_width) {
                    used += button_gap + button_widths[end];
                    ++end;
                }
                CLAY({.layout = {
                    .sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(button_height)},
                    .childGap = button_gap,
                    .layoutDirection = CLAY_LEFT_TO_RIGHT
                }}) {
                    for (size_t i = first; i < end; ++i) {
                        CLAY({.id = CLAY_IDI("Toolbar button", (uint32_t)i), .layout.sizing = {
                            CLAY_SIZING_FIXED(button_widths[i]), CLAY_SIZING_FIXED(button_height)
                        }}) {}
                    }
                }
                first = end;
            }
        }
        CLAY({.layout = {
            .sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0)},
            .layoutDirection = CLAY_LEFT_TO_RIGHT
        }}) {
            CLAY({.id = CLAY_ID("Project Tree"), .layout.sizing = {
                CLAY_SIZING_FIXED(tree), CLAY_SIZING_GROW(0)
            }}) {}
            CLAY({.id = CLAY_ID("Splitter"), .layout.sizing = {
                CLAY_SIZING_FIXED(6), CLAY_SIZING_GROW(0)
            }}) {}
            CLAY({.id = CLAY_ID("Documents"), .layout.sizing = {
                CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0)
            }}) {}
            CLAY({.id = CLAY_ID("Properties"), .layout.sizing = {
                CLAY_SIZING_FIXED(196), CLAY_SIZING_GROW(0)
            }}) {}
        }
        CLAY({.id = CLAY_ID("Status"), .layout.sizing = {
            CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(24)
        }}) {}
    }
    Clay_EndLayout();

    for (size_t i = 0; i < button_count; ++i)
        buttons[i] = element_rect(CLAY_IDI("Toolbar button", (uint32_t)i));
    return (PrototypeLayoutRects){
        .tree = element_rect(CLAY_ID("Project Tree")),
        .splitter = element_rect(CLAY_ID("Splitter")),
        .documents = element_rect(CLAY_ID("Documents")),
        .properties = element_rect(CLAY_ID("Properties")),
        .status = element_rect(CLAY_ID("Status"))
    };
}
