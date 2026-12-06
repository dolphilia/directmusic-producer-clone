#include "RetainedMenuLayout.h"

#include <stdlib.h>

#define CLAY_IMPLEMENTATION
#include <clay.h>

static void layout_error(Clay_ErrorData error)
{
    bool *failed = error.userData;
    *failed = true;
}

static Clay_ElementId row_id(size_t row)
{
    return CLAY_IDI("Producer menu row", (uint32_t)row);
}

bool producer_layout_menu_rows(float width, const float *heights, size_t count, UicRect *bounds)
{
    float height = 0;
    for (size_t row = 0; row < count; ++row) height += heights[row];

    const uint32_t capacity = Clay_MinMemorySize();
    void *memory = malloc(capacity);
    if (!memory) return false;
    Clay_Context *previous = Clay_GetCurrentContext();
    bool failed = false;
    const Clay_Context *context = Clay_Initialize(Clay_CreateArenaWithCapacityAndMemory(capacity, memory),
        (Clay_Dimensions){width, height}, (Clay_ErrorHandler){layout_error, &failed});

    if (context && !failed) {
        Clay_BeginLayout();
        CLAY({.layout = {.sizing = {CLAY_SIZING_FIXED(width), CLAY_SIZING_FIXED(height)},
                         .layoutDirection = CLAY_TOP_TO_BOTTOM}}) {
            for (size_t row = 0; row < count; ++row) {
                CLAY({.id = row_id(row),
                      .layout.sizing = {CLAY_SIZING_FIXED(width), CLAY_SIZING_FIXED(heights[row])}}) {}
            }
        }
        Clay_EndLayout();
        for (size_t row = 0; row < count && !failed; ++row) {
            const Clay_ElementData element = Clay_GetElementData(row_id(row));
            if (!element.found) {
                failed = true;
                break;
            }
            const Clay_BoundingBox box = element.boundingBox;
            bounds[row] = (UicRect){box.x, box.y, box.width, box.height};
        }
    }

    const bool succeeded = context && !failed;
    Clay_SetCurrentContext(previous);
    free(memory);
    return succeeded;
}
