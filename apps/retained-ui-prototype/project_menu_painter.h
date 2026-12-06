#ifndef RETAINED_UI_PROJECT_MENU_PAINTER_H
#define RETAINED_UI_PROJECT_MENU_PAINTER_H

#include "ui.h"
#include <CoreGraphics/CoreGraphics.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ProjectMenuPainter ProjectMenuPainter;
ProjectMenuPainter *project_menu_painter_create(void);
void project_menu_painter_destroy(ProjectMenuPainter *painter);
float project_menu_measure(const char *text, float height);
CGImageRef project_menu_image(ProjectMenuPainter *painter, const UiFrame *frame, UiRect bounds,
                              double scale) CF_RETURNS_RETAINED;

#ifdef __cplusplus
}
#endif
#endif
