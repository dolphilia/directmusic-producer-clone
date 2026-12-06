#include "scene_layout.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define CLAY_IMPLEMENTATION
#include <clay.h>

struct SceneLayout {
    Clay_Context *context;
    void *arena;
    bool failed;
};

static void report_layout_error(Clay_ErrorData error)
{
    SceneLayout *layout = error.userData;
    layout->failed = true;
    fprintf(stderr, "Clay layout: %.*s\n", (int)error.errorText.length, error.errorText.chars);
}

SceneLayout *scene_layout_create(void)
{
    SceneLayout *layout = calloc(1, sizeof(*layout));
    if (!layout) return NULL;
    const size_t capacity = Clay_MinMemorySize();
    layout->arena = malloc(capacity);
    if (layout->arena) {
        Clay_Context *previous = Clay_GetCurrentContext();
        layout->context = Clay_Initialize(Clay_CreateArenaWithCapacityAndMemory(capacity, layout->arena),
            (Clay_Dimensions){0, 0}, (Clay_ErrorHandler){report_layout_error, layout});
        Clay_SetCurrentContext(previous);
    }
    if (layout->context && !layout->failed) return layout;
    scene_layout_destroy(layout);
    return NULL;
}

void scene_layout_destroy(SceneLayout *layout)
{
    if (!layout) return;
    if (layout->context && Clay_GetCurrentContext() == layout->context) Clay_SetCurrentContext(NULL);
    free(layout->arena);
    free(layout);
}

static Clay_ElementId box_id(SceneBox box) { return CLAY_IDI("Retained UI layout", (uint32_t)box); }

static void header(void)
{
    CLAY({.id = box_id(SCENE_HEADER), .layout = {
        .sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(84)}, .padding = {28, 28, 16, 0},
        .childGap = 3, .layoutDirection = CLAY_TOP_TO_BOTTOM
    }}) {
        CLAY({.id = box_id(SCENE_TITLE), .layout.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(33)}}) {}
        CLAY({.id = box_id(SCENE_DESCRIPTION), .layout.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(20)}}) {}
    }
}

static void toolbar(bool compact)
{
    CLAY({.layout = {
        .sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(66)}, .padding = {28, 28, 14, 14}, .childGap = 6
    }}) {
        CLAY({.id = box_id(SCENE_VIEW_MENU), .layout.sizing = {CLAY_SIZING_FIXED(130), CLAY_SIZING_FIXED(38)}}) {}
        if (compact) {
            CLAY({.layout.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(0)}}) {}
        }
        CLAY({.id = box_id(SCENE_ACTIONS), .layout.sizing = {CLAY_SIZING_FIXED(158), CLAY_SIZING_FIXED(38)}}) {}
    }
}

static void table(void)
{
    CLAY({.id = box_id(SCENE_TABLE), .layout = {
        .sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0)}, .layoutDirection = CLAY_TOP_TO_BOTTOM
    }}) {
        CLAY({.layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(38)}, .padding = {12, 12, 4, 0}}}) {
            CLAY({.id = box_id(SCENE_TABLE_TITLE), .layout.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(28)}}) {}
        }
        CLAY({.id = box_id(SCENE_VIEWPORT), .layout.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0)}}) {}
    }
}

static void properties(bool compact)
{
    const Clay_SizingAxis width = compact ? CLAY_SIZING_GROW(0) : CLAY_SIZING_FIXED(272);
    const Clay_SizingAxis height = compact ? CLAY_SIZING_FIXED(116) : CLAY_SIZING_GROW(0);
    CLAY({.id = box_id(SCENE_PROPERTIES), .layout = {
        .sizing = {width, height}, .padding = {16, 20, 12, 0}, .layoutDirection = CLAY_TOP_TO_BOTTOM
    }}) {
        CLAY({.id = box_id(SCENE_PROPERTIES_TITLE), .layout.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(24)}}) {}
        CLAY({.layout.sizing = {CLAY_SIZING_FIXED(0), CLAY_SIZING_FIXED(12)}}) {}
        CLAY({.id = box_id(SCENE_FIELD), .layout.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(32)}}) {}
        CLAY({.layout.sizing = {CLAY_SIZING_FIXED(0), CLAY_SIZING_FIXED(8)}}) {}
        CLAY({.id = box_id(SCENE_FIELD_HINT), .layout.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(28)}}) {}
        if (!compact) {
            CLAY({.layout.sizing = {CLAY_SIZING_FIXED(0), CLAY_SIZING_FIXED(7)}}) {}
            CLAY({.id = box_id(SCENE_KEY_HINT), .layout.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(22)}}) {}
            CLAY({.layout.sizing = {CLAY_SIZING_FIXED(0), CLAY_SIZING_FIXED(2)}}) {}
            CLAY({.id = box_id(SCENE_ESCAPE_HINT), .layout.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(22)}}) {}
        }
    }
}

static void footer(void)
{
    CLAY({.layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(66)}, .padding = {28, 28, 16, 0}}}) {
        CLAY({.id = box_id(SCENE_STATUS), .layout.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(30)}}) {}
    }
}

bool scene_layout_arrange(SceneLayout *layout, float width, float height, SceneGeometry *geometry)
{
    if (!isfinite(width) || !isfinite(height) || width <= 0 || height <= 0) return false;
    Clay_Context *previous = Clay_GetCurrentContext();
    Clay_SetCurrentContext(layout->context);
    layout->failed = false;
    const bool compact = width < 700;
    Clay_SetLayoutDimensions((Clay_Dimensions){width, height});
    Clay_BeginLayout();
    CLAY({.id = box_id(SCENE_ROOT), .layout = {
        .sizing = {CLAY_SIZING_FIXED(width), CLAY_SIZING_FIXED(height)}, .layoutDirection = CLAY_TOP_TO_BOTTOM
    }}) {
        header();
        toolbar(compact);
        CLAY({.layout = {
            .sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0)}, .padding = {28, 28, 0, 0},
            .childGap = compact ? 12 : 16, .layoutDirection = compact ? CLAY_TOP_TO_BOTTOM : CLAY_LEFT_TO_RIGHT
        }}) {
            if (compact) properties(true);
            table();
            if (!compact) properties(false);
        }
        footer();
    }
    Clay_EndLayout();

    SceneGeometry result = {0};
    for (SceneBox box = SCENE_ROOT; box < SCENE_BOX_COUNT && !layout->failed; ++box) {
        if (compact && (box == SCENE_KEY_HINT || box == SCENE_ESCAPE_HINT)) continue;
        const Clay_ElementData element = Clay_GetElementData(box_id(box));
        if (!element.found) {
            layout->failed = true;
            break;
        }
        const Clay_BoundingBox bounds = element.boundingBox;
        result.bounds[box] = (UiRect){bounds.x, bounds.y, bounds.width, bounds.height};
    }
    Clay_SetCurrentContext(previous);
    if (layout->failed) return false;
    *geometry = result;
    return true;
}
