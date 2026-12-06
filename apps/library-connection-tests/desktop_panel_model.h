#ifndef DESKTOP_PANEL_MODEL_H
#define DESKTOP_PANEL_MODEL_H

#include <accessibilitybridge/accessibilitybridge.h>
#include <uisurface/uisurface.h>

enum node_id {
    WORKSPACE = 1, TREE, PROJECT, SEQUENCE, OPEN_MENU, MENU, UNAVAILABLE,
    DETAILS, SORT, SORT_MENU, BY_NAME
};

typedef enum {
    PANEL_KEY_TAB, PANEL_KEY_SPACE, PANEL_KEY_ENTER, PANEL_KEY_ESCAPE,
    PANEL_KEY_LEFT, PANEL_KEY_RIGHT, PANEL_KEY_DOWN, PANEL_KEY_UP
} panel_key;

typedef struct {
    ab_bridge *tree;
    uisurface *surface;
    void (*repaint_labels)(void *host);
    void *host;
    double width, height;
    ab_id focused, selected, pressed, menu_origin;
    bool expanded, details, menu_open, submenu_open, alternate_swatch;
} panel_model;

extern const uisurface_rect panel_swatch_rect;

void panel_model_open(panel_model *app, void (*repaint_labels)(void *), void *host);
void panel_model_close(panel_model *app);
void panel_model_geometry(void *opaque, uisurface *surface, uisurface_result result);
void panel_model_pointer(panel_model *app, bool down, double x, double y);
bool panel_model_key(panel_model *app, panel_key key_code);
void panel_model_patch(panel_model *app);

#endif
