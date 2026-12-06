#ifndef RETAINED_UI_SCENE_H
#define RETAINED_UI_SCENE_H

#include "ui.h"
#include "scene_layout.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { SCENE_TRACKS = 12, SCENE_PROJECT_ROWS = 7, SCENE_PROJECT_ITEMS = 19, SCENE_IMPORT_ITEMS = 4 };
typedef enum { SCENE_SORT_FILENAME, SCENE_SORT_TYPE, SCENE_SORT_SIZE, SCENE_SORT_COUNT } SceneSort;

typedef struct {
    Ui *ui;
    SceneLayout *layout;
    UiId boxes[SCENE_BOX_COUNT];
    UiId view, actions, table, viewport, rows, properties, field, status;
    UiId menu, paste, submenu, merge, overwrite, disabled, tracks[SCENE_TRACKS];
    UiId view_menu, first_track, last_track;
    UiId project_menu, project_items[SCENE_PROJECT_ITEMS], sort_item, sort_panel, sort_choices[SCENE_SORT_COUNT];
    UiId import_panel, import_items[SCENE_IMPORT_ITEMS], paste_item;
    unsigned row_order[SCENE_TRACKS];
    SceneSort sort;
    UiRect viewport_bounds;
    float width, height, scroll;
    bool valid, project_tree, project_japanese;
} Scene;

typedef struct {
    void *context;
    void (*fill)(void *, UiRect bounds, UiRect clip, uint32_t argb);
    void (*text)(void *, UiRect bounds, UiRect clip, const char *text, float size, uint32_t argb);
} ScenePainter;

bool scene_create(Scene *scene, float width, float height);
bool scene_use_project_tree(Scene *scene, bool japanese);
void scene_measure_project_menus(Scene *scene, float (*measure)(const char *, float));
float scene_project_menu_text_height(const char *label);
UiId scene_replace_project_row(Scene *scene, UiId id);
void scene_destroy(Scene *scene);
bool scene_resize(Scene *scene, float width, float height);
void scene_scroll(Scene *scene, float points);
bool scene_context_menu(Scene *scene, float x, float y);
bool scene_keyboard_context_menu(Scene *scene);
void scene_perform(Scene *scene, UiId activated);
void scene_paint(const UiFrame *frame, bool overlay, const ScenePainter *painter);

#ifdef __cplusplus
}
#endif
#endif
