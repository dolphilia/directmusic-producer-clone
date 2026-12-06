#ifndef RETAINED_UI_SCENE_LAYOUT_H
#define RETAINED_UI_SCENE_LAYOUT_H

#include "ui.h"

typedef struct SceneLayout SceneLayout;

typedef enum {
    SCENE_ROOT, SCENE_HEADER, SCENE_TITLE, SCENE_DESCRIPTION, SCENE_VIEW_MENU, SCENE_ACTIONS,
    SCENE_TABLE, SCENE_TABLE_TITLE, SCENE_VIEWPORT, SCENE_PROPERTIES, SCENE_PROPERTIES_TITLE,
    SCENE_FIELD, SCENE_FIELD_HINT, SCENE_KEY_HINT, SCENE_ESCAPE_HINT, SCENE_STATUS, SCENE_BOX_COUNT
} SceneBox;

typedef struct { UiRect bounds[SCENE_BOX_COUNT]; } SceneGeometry;

SceneLayout *scene_layout_create(void);
void scene_layout_destroy(SceneLayout *layout);
/* Returns rectangles in window coordinates. The caller applies them to the retained tree. */
bool scene_layout_arrange(SceneLayout *layout, float width, float height, SceneGeometry *geometry);

#endif
