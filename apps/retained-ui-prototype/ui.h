#ifndef RETAINED_UI_H
#define RETAINED_UI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned UiId;
enum { UI_NONE = 0, UI_NODE_LIMIT = 96, UI_POPUP_LIMIT = 4 };

typedef struct Ui Ui;
typedef struct { float x, y, width, height; } UiRect;

typedef enum {
    UI_GROUP, UI_LABEL, UI_BUTTON, UI_MENU_TRIGGER, UI_MENU, UI_MENU_ITEM, UI_NATIVE_SLOT, UI_MENU_SEPARATOR
} UiRole;

typedef struct {
    UiId parent;
    UiRole role;
    UiRect bounds;
    const char *text;
    uint32_t background;
    bool clip_children;
} UiNode;

typedef struct {
    UiId id, parent;             /* A popup panel's parent is its opening item. */
    UiRole role;
    UiRect bounds, clip;
    const char *text;
    uint32_t background;
    unsigned layer;
    bool enabled, hovered, focused, pressed, opens_menu, checked;
    uint64_t popup_generation;
} UiEntry;

typedef struct { UiEntry entries[UI_NODE_LIMIT]; size_t count; } UiFrame;

typedef enum { UI_MOVE, UI_PRESS, UI_RELEASE, UI_LEAVE } UiPointer;
typedef enum {
    UI_TAB, UI_BACK_TAB, UI_UP, UI_DOWN, UI_LEFT, UI_RIGHT, UI_ENTER, UI_ESCAPE
} UiKey;

/* Single UI thread. IDs are never reused during a Ui's lifetime. */
Ui *ui_create(float width, float height);
void ui_destroy(Ui *ui);
void ui_resize(Ui *ui, float width, float height);
UiId ui_add(Ui *ui, UiNode node);
void ui_remove(Ui *ui, UiId id);
void ui_set_bounds(Ui *ui, UiId id, UiRect bounds);
/* Call after applying a batch of layout bounds. Prunes clipped popup anchors. */
void ui_finish_layout(Ui *ui);
void ui_set_visible(Ui *ui, UiId id, bool visible);
void ui_set_enabled(Ui *ui, UiId id, bool enabled);
void ui_set_checked(Ui *ui, UiId id, bool checked);
bool ui_set_text(Ui *ui, UiId id, const char *text);
void ui_link_menu(Ui *ui, UiId owner, UiId menu);

/* Frames are in back-to-front order. Text pointers last until the next tree mutation. */
void ui_frame(const Ui *ui, UiFrame *frame);
UiId ui_hit(const Ui *ui, float x, float y);
UiId ui_focus(const Ui *ui);
unsigned ui_popup_count(const Ui *ui);
bool ui_context_menu(Ui *ui, UiId owner, UiId menu, float x, float y);
bool ui_context_menu_at_owner(Ui *ui, UiId owner, UiId menu);
void ui_close_menus(Ui *ui);
void ui_cancel_pointer(Ui *ui);

/* Return the activated ID, or UI_NONE. Call the application after dispatch returns. */
UiId ui_pointer(Ui *ui, UiPointer event, float x, float y);
UiId ui_key(Ui *ui, UiKey key);
/* Activate a visible, enabled menu item without synthesizing pointer input.
   On success, a submenu may have opened or a command ID is returned in activated. */
bool ui_press_menu_item(Ui *ui, UiId id, UiId *activated);
bool ui_contains(UiRect rect, float x, float y);

#ifdef __cplusplus
}
#endif

#endif
