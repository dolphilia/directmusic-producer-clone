#include "ui.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    UiNode node;
    char *text;
    UiId id, menu;
    bool visible, enabled, checked;
} Element;

typedef struct {
    UiId owner, panel, previous_focus;
    float x, y;
    bool context;
    uint64_t generation;
} Popup;

struct Ui {
    Element elements[UI_NODE_LIMIT];
    Popup popups[UI_POPUP_LIMIT];
    UiRect viewport;
    size_t count;
    UiId next_id, focus, hover, pressed;
    unsigned depth;
    uint64_t popup_generation;
};

static float minf(float a, float b) { return a < b ? a : b; }
static float maxf(float a, float b) { return a > b ? a : b; }

static UiRect intersection(UiRect a, UiRect b)
{
    const float x = maxf(a.x, b.x), y = maxf(a.y, b.y);
    return (UiRect){x, y, maxf(0, minf(a.x + a.width, b.x + b.width) - x),
        maxf(0, minf(a.y + a.height, b.y + b.height) - y)};
}

bool ui_contains(UiRect rect, float x, float y)
{
    return x >= rect.x && y >= rect.y && x < rect.x + rect.width && y < rect.y + rect.height;
}

static size_t slot_in(const Element *elements, size_t count, UiId id)
{
    size_t first = 0, end = count;
    while (first < end) {
        const size_t middle = first + (end - first) / 2;
        if (elements[middle].id < id) first = middle + 1;
        else end = middle;
    }
    return first < count && elements[first].id == id ? first : count;
}

static size_t slot_for(const Ui *ui, UiId id)
{
    return slot_in(ui->elements, ui->count, id);
}

static const Element *lookup(const Ui *ui, UiId id)
{
    const size_t slot = slot_for(ui, id);
    return slot < ui->count ? &ui->elements[slot] : NULL;
}

static Element *lookup_mutable(Ui *ui, UiId id)
{
    const size_t slot = slot_for(ui, id);
    return slot < ui->count ? &ui->elements[slot] : NULL;
}

static bool available(const Ui *ui, UiId id)
{
    if (!id) return false;
    while (id) {
        const Element *element = lookup(ui, id);
        if (!element || !element->visible || !element->enabled) return false;
        id = element->node.parent;
    }
    return true;
}

Ui *ui_create(float width, float height)
{
    Ui *ui = calloc(1, sizeof(*ui));
    if (ui) ui_resize(ui, width, height);
    return ui;
}

void ui_destroy(Ui *ui)
{
    if (!ui) return;
    for (size_t i = 0; i < ui->count; ++i) free(ui->elements[i].text);
    free(ui);
}

void ui_resize(Ui *ui, float width, float height)
{
    ui->viewport = (UiRect){0, 0, maxf(0, width), maxf(0, height)};
}

bool ui_set_text(Ui *ui, UiId id, const char *text)
{
    Element *element = lookup_mutable(ui, id);
    if (!element) return false;
    char *copy = NULL;
    if (text) {
        const size_t size = strlen(text) + 1;
        copy = malloc(size);
        if (!copy) return false;
        memcpy(copy, text, size);
    }
    free(element->text);
    element->text = copy;
    element->node.text = copy;
    return true;
}

UiId ui_add(Ui *ui, UiNode node)
{
    if (ui->count == UI_NODE_LIMIT || ui->next_id == UINT_MAX
        || (node.parent && !lookup(ui, node.parent))) return UI_NONE;
    const UiId id = ++ui->next_id;
    ui->elements[ui->count++] = (Element){.node = node, .id = id, .visible = true, .enabled = true};
    if (ui_set_text(ui, id, node.text)) return id;
    ui->elements[--ui->count] = (Element){0};
    return UI_NONE;
}

static void close_to(Ui *ui, unsigned depth)
{
    if (depth >= ui->depth) return;
    const UiId previous = ui->popups[depth].previous_focus;
    ui->depth = depth;
    ui->focus = available(ui, previous) ? previous : UI_NONE;
    ui->hover = UI_NONE;
    ui->pressed = UI_NONE;
}

void ui_close_menus(Ui *ui) { close_to(ui, 0); }

void ui_cancel_pointer(Ui *ui) {
    ui->hover = UI_NONE;
    ui->pressed = UI_NONE;
}

static void discard_unavailable_state(Ui *ui)
{
    for (unsigned i = 0; i < ui->depth; ++i) {
        if (!available(ui, ui->popups[i].owner) || !available(ui, ui->popups[i].panel)) {
            close_to(ui, i);
            break;
        }
    }
    if (!available(ui, ui->focus)) ui->focus = UI_NONE;
    if (!available(ui, ui->hover)) ui->hover = UI_NONE;
    if (!available(ui, ui->pressed)) ui->pressed = UI_NONE;
}

void ui_remove(Ui *ui, UiId id)
{
    const size_t first = slot_for(ui, id);
    if (first == ui->count) return;
    size_t kept = first;
    for (size_t i = first; i < ui->count; ++i) {
        const Element element = ui->elements[i];
        /* A parent always precedes its children. Look up the parent in the
           already compacted prefix so that dropping it drops its subtree. */
        if (element.id == id || (element.node.parent && slot_in(ui->elements, kept, element.node.parent) == kept)) {
            free(element.text);
            continue;
        }
        ui->elements[kept++] = element;
    }
    ui->count = kept;
    discard_unavailable_state(ui);
}

void ui_set_bounds(Ui *ui, UiId id, UiRect bounds)
{
    Element *element = lookup_mutable(ui, id);
    if (element) element->node.bounds = bounds;
}

void ui_set_visible(Ui *ui, UiId id, bool visible)
{
    Element *element = lookup_mutable(ui, id);
    if (!element) return;
    element->visible = visible;
    discard_unavailable_state(ui);
}

void ui_set_enabled(Ui *ui, UiId id, bool enabled)
{
    Element *element = lookup_mutable(ui, id);
    if (!element) return;
    element->enabled = enabled;
    discard_unavailable_state(ui);
}

void ui_set_checked(Ui *ui, UiId id, bool checked)
{
    Element *element = lookup_mutable(ui, id);
    if (element) element->checked = checked;
}

static bool is_menu(const Ui *ui, UiId id)
{
    const Element *element = lookup(ui, id);
    return element && element->node.role == UI_MENU && element->node.parent == UI_NONE;
}

void ui_link_menu(Ui *ui, UiId owner, UiId menu)
{
    Element *element = lookup_mutable(ui, owner);
    if (element && is_menu(ui, menu)) element->menu = menu;
}

static void append_tree(const Ui *ui, UiFrame *frame, size_t slot, UiRect bounds,
                        UiRect clip, unsigned layer, bool ancestors_enabled)
{
    const Element *element = &ui->elements[slot];
    const UiId id = element->id;
    if (!element->visible) return;
    const bool enabled = ancestors_enabled && element->enabled;
    const UiRect visible = intersection(clip, bounds);
    if (visible.width > 0 && visible.height > 0) {
        frame->entries[frame->count++] = (UiEntry){id, element->node.parent, element->node.role, bounds, visible,
            element->text, element->node.background, layer, enabled, ui->hover == id,
            ui->focus == id, ui->pressed == id, is_menu(ui, element->menu), element->checked,
            layer ? ui->popups[layer - 1].generation : 0};
    }
    if (element->node.clip_children) clip = visible;
    if (clip.width <= 0 || clip.height <= 0) return;
    for (size_t child = slot + 1; child < ui->count; ++child) {
        const UiNode *node = &ui->elements[child].node;
        if (node->parent != id) continue;
        UiRect child_bounds = node->bounds;
        child_bounds.x += bounds.x;
        child_bounds.y += bounds.y;
        append_tree(ui, frame, child, child_bounds, clip, layer, enabled);
    }
}

static const UiEntry *entry_for(const UiFrame *frame, UiId id)
{
    for (size_t i = 0; i < frame->count; ++i)
        if (frame->entries[i].id == id) return &frame->entries[i];
    return NULL;
}

void ui_frame(const Ui *ui, UiFrame *frame)
{
    frame->count = 0;
    for (size_t i = 0; i < ui->count; ++i) {
        const UiNode *node = &ui->elements[i].node;
        if (!node->parent && node->role != UI_MENU)
            append_tree(ui, frame, i, node->bounds, ui->viewport, 0, true);
    }
    for (unsigned i = 0; i < ui->depth; ++i) {
        const Popup *popup = &ui->popups[i];
        const UiEntry *owner = entry_for(frame, popup->owner);
        const size_t slot = slot_for(ui, popup->panel);
        if (!owner || slot == ui->count) break;
        const UiRect anchor = owner->clip;
        UiRect panel = ui->elements[slot].node.bounds;
        if (popup->context) {
            panel.x = popup->x;
            panel.y = popup->y;
        } else if (i == 0) {
            panel.x = anchor.x;
            panel.y = anchor.y + anchor.height + 4;
            if (panel.y + panel.height > ui->viewport.height) panel.y = anchor.y - panel.height - 4;
        } else {
            panel.x = anchor.x + anchor.width;
            panel.y = anchor.y - 4;
            if (panel.x + panel.width > ui->viewport.width) panel.x = anchor.x - panel.width;
        }
        panel.x = maxf(0, minf(panel.x, ui->viewport.width - panel.width));
        panel.y = maxf(0, minf(panel.y, ui->viewport.height - panel.height));
        const size_t first = frame->count;
        append_tree(ui, frame, slot, panel, ui->viewport, i + 1, true);
        if (first < frame->count && frame->entries[first].id == popup->panel)
            frame->entries[first].parent = popup->owner;
    }
}

static bool focusable(const UiEntry *entry)
{
    return entry->enabled && (entry->role == UI_BUTTON || entry->role == UI_MENU_TRIGGER
        || entry->role == UI_MENU_ITEM);
}

void ui_finish_layout(Ui *ui)
{
    UiFrame frame;
    ui_frame(ui, &frame);
    for (unsigned i = 0; i < ui->depth; ++i) {
        if (!entry_for(&frame, ui->popups[i].panel)) {
            close_to(ui, i);
            break;
        }
    }
    if (!entry_for(&frame, ui->focus)) ui->focus = UI_NONE;
    if (!entry_for(&frame, ui->pressed)) ui->pressed = UI_NONE;
    if (!entry_for(&frame, ui->hover)) ui->hover = UI_NONE;
}

static const UiEntry *pick(const UiFrame *frame, float x, float y)
{
    for (size_t i = frame->count; i > 0; --i) {
        const UiEntry *entry = &frame->entries[i - 1];
        if (entry->role != UI_GROUP && entry->role != UI_LABEL && ui_contains(entry->clip, x, y))
            return entry;
    }
    return NULL;
}

UiId ui_hit(const Ui *ui, float x, float y)
{
    UiFrame frame;
    ui_frame(ui, &frame);
    const UiEntry *entry = pick(&frame, x, y);
    return entry && (!ui->depth || entry->layer != 0) ? entry->id : UI_NONE;
}

UiId ui_focus(const Ui *ui) { return ui->focus; }
unsigned ui_popup_count(const Ui *ui) { return ui->depth; }

static void move_focus(Ui *ui, bool backwards)
{
    UiFrame frame;
    ui_frame(ui, &frame);
    UiId ids[UI_NODE_LIMIT];
    size_t count = 0, found = 0;
    for (size_t i = 0; i < frame.count; ++i) {
        const UiEntry *entry = &frame.entries[i];
        if (entry->layer != ui->depth || !focusable(entry)) continue;
        if (entry->id == ui->focus) found = count + 1;
        ids[count++] = entry->id;
    }
    if (!count) return;
    const size_t next = backwards ? (found ? (found + count - 2) % count : count - 1) : found % count;
    ui->focus = ids[next];
}

static bool open_popup(Ui *ui, UiId owner, UiId panel, const UiEntry *entry, bool context, float x, float y)
{
    if (!entry || !entry->enabled || !available(ui, panel) || !is_menu(ui, panel)
        || entry->layer >= UI_POPUP_LIMIT || ui->popup_generation == UINT64_MAX) return false;
    for (unsigned i = 0; i < entry->layer; ++i)
        if (ui->popups[i].panel == panel) return false;
    close_to(ui, entry->layer);
    ui->popups[ui->depth++] = (Popup){owner, panel, owner, x, y, context, ++ui->popup_generation};
    ui->focus = UI_NONE;
    ui->hover = UI_NONE;
    ui->pressed = UI_NONE;
    move_focus(ui, false);
    return true;
}

static bool open_context(Ui *ui, UiId owner, UiId menu, bool point_anchor, float x, float y)
{
    UiFrame frame;
    ui_frame(ui, &frame);
    const UiEntry *entry = entry_for(&frame, owner);
    return entry && entry->layer == 0 && open_popup(ui, owner, menu, entry, point_anchor, x, y);
}

bool ui_context_menu(Ui *ui, UiId owner, UiId menu, float x, float y)
{
    return open_context(ui, owner, menu, true, x, y);
}

bool ui_context_menu_at_owner(Ui *ui, UiId owner, UiId menu)
{
    return open_context(ui, owner, menu, false, 0, 0);
}

static UiId activate(Ui *ui, const UiEntry *entry)
{
    if (!entry || !focusable(entry)) return UI_NONE;
    if (entry->opens_menu) {
        open_popup(ui, entry->id, lookup(ui, entry->id)->menu, entry, false, 0, 0);
        return UI_NONE;
    }
    if (entry->layer) ui_close_menus(ui);
    return entry->id;
}

bool ui_press_menu_item(Ui *ui, UiId id, UiId *activated)
{
    *activated = UI_NONE;
    UiFrame frame;
    ui_frame(ui, &frame);
    const UiEntry *entry = entry_for(&frame, id);
    if (!entry || entry->role != UI_MENU_ITEM || !entry->layer || !entry->enabled) return false;
    if (entry->opens_menu)
        return open_popup(ui, id, lookup(ui, id)->menu, entry, false, 0, 0);
    *activated = activate(ui, entry);
    return true;
}

UiId ui_pointer(Ui *ui, UiPointer event, float x, float y)
{
    UiFrame frame;
    ui_frame(ui, &frame);
    const UiEntry *entry = event == UI_LEAVE ? NULL : pick(&frame, x, y);
    if (ui->depth && (!entry || entry->layer == 0)) {
        if (event == UI_PRESS) {
            const UiId owner = ui->popups[0].owner;
            const Element *owner_element = lookup(ui, owner);
            if (entry && entry->id != owner && entry->role == UI_MENU_TRIGGER && entry->enabled
                && owner_element && owner_element->node.role == UI_MENU_TRIGGER
                && entry->parent == owner_element->node.parent
                && open_popup(ui, entry->id, lookup(ui, entry->id)->menu, entry, false, 0, 0)) return UI_NONE;
            ui_close_menus(ui);
        }
        entry = NULL;
    }
    const UiId target = entry && focusable(entry) ? entry->id : UI_NONE;
    ui->hover = target;
    if (event == UI_PRESS) {
        if (entry && entry->layer < ui->depth) close_to(ui, entry->layer);
        ui->pressed = target;
        if (target) ui->focus = target;
    }
    if (event == UI_RELEASE) {
        const bool clicked = target && ui->pressed == target;
        ui->pressed = UI_NONE;
        if (clicked) return activate(ui, entry);
    }
    return UI_NONE;
}

UiId ui_key(Ui *ui, UiKey key)
{
    switch (key) {
        case UI_ESCAPE:
        case UI_LEFT:
            if (ui->depth) close_to(ui, ui->depth - 1);
            break;
        case UI_UP:
        case UI_DOWN:
            if (ui->depth) move_focus(ui, key == UI_UP);
            break;
        case UI_TAB:
        case UI_BACK_TAB:
            move_focus(ui, key == UI_BACK_TAB);
            break;
        case UI_ENTER:
        case UI_RIGHT: {
            UiFrame frame;
            ui_frame(ui, &frame);
            const UiEntry *entry = entry_for(&frame, ui->focus);
            if (key == UI_ENTER || (entry && entry->opens_menu)) return activate(ui, entry);
            break;
        }
    }
    return UI_NONE;
}
