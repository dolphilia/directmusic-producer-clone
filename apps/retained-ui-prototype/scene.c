#include "scene.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define INK UINT32_C(0xff172a33)
#define TEAL UINT32_C(0xff096765)
#define PAPER UINT32_C(0xfffbfcfc)
#define LINE UINT32_C(0xffd5dedf)
#define ACTIVE UINT32_C(0xffd0ebe8)
#define MUTED UINT32_C(0xff62737b)

enum { ROW_HEIGHT = 32 };

/* Names and bytes from the existing Windows Focus Baseline.pro size-order
   capture. These seven comparison rows are all Segment files. */
static const struct {
    const char *name;
    unsigned bytes;
} project_rows[SCENE_PROJECT_ROWS] = {
    {"Audition.sgp", 354}, {"EditPosition.sgp", 402}, {"Velocity.sgp", 534},
    {"MixedRulers.sgp", 604}, {"DockOther.sgp", 1796}, {"DockTarget.sgp", 1798}, {"DenseStrips.sgp", 2794},
};

typedef struct {
    const char *english, *japanese;
    bool disabled;
} ProjectMenuRow;

enum {
    PROJECT_IMPORT = 5, PROJECT_PASTE = 11, PROJECT_SORT = 16,
    PROJECT_MENU_ROW_HEIGHT = 17, PROJECT_MENU_SEPARATOR_HEIGHT = 9
};

/* Root order and translations from Main.cpp and JapaneseText.inc, with
   the captured Windows Focus Baseline project name. */
static const ProjectMenuRow project_menu_rows[SCENE_PROJECT_ITEMS] = {
    {"New...", "新規...", false},
    {"Insert Files...", "ファイルを挿入...", false},
    {0},
    {"New Folder", "新規フォルダー", false},
    {0},
    {"Import", "読み込み", false},
    {0},
    {"Save Windows Focus Baseline", "Windows Focus Baseline を保存", false},
    {"Duplicate Windows Focus Baseline...", "Windows Focus Baseline を複製...", false},
    {"Close Windows Focus Baseline", "Windows Focus Baseline を閉じる", false},
    {0},
    {"Paste", "ペースト", true},
    {0},
    {"Delete", "削除", false},
    {"Rename...", "名前を変更...", false},
    {0},
    {"Sort Tree", "ツリーを並べ替え", false},
    {0},
    {"Properties", "プロパティ", false},
};

static const ProjectMenuRow project_import_rows[SCENE_IMPORT_ITEMS] = {
    {"MIDI File(s) as Segment(s)...", "MIDIファイルをセグメントとして読み込み...", false},
    {"Wave File(s) as Segment(s)...", "WAVファイルをセグメントとして読み込み...", false},
    {"Wave File(s) as Segment Variation(s)...", "WAVファイルをセグメントのバリエーションとして読み込み...", false},
    {"IMA Section File as Segment...", "IMA Sectionファイルをセグメントとして読み込み...", true},
};

static const ProjectMenuRow project_sort_rows[SCENE_SORT_COUNT] = {
    {"by Filename", "ファイル名順", false},
    {"by File Type", "ファイル形式順", false},
    {"by File Size", "ファイルサイズ順", false},
};

static UiId add(Scene *scene, UiId parent, UiRole role, UiRect bounds, const char *text,
                uint32_t background, bool clip)
{
    const UiId id = ui_add(scene->ui, (UiNode){parent, role, bounds, text, background, clip});
    if (!id) scene->valid = false;
    return id;
}

static UiId add_box(Scene *scene, SceneBox box, UiId parent, UiRole role, const char *text,
                    uint32_t background, bool clip)
{
    const UiId id = add(scene, parent, role, (UiRect){0}, text, background, clip);
    scene->boxes[box] = id;
    return id;
}

bool scene_create(Scene *scene, float width, float height)
{
    *scene = (Scene){.ui = ui_create(width, height), .layout = scene_layout_create(), .valid = true};
    if (!scene->ui || !scene->layout) {
        scene_destroy(scene);
        return false;
    }
    const UiId root = add_box(scene, SCENE_ROOT, UI_NONE, UI_GROUP, NULL, 0xffe8efee, true);
    const UiId header = add_box(scene, SCENE_HEADER, root, UI_GROUP, NULL, 0xff17333b, true);
    add_box(scene, SCENE_TITLE, header, UI_LABEL, "Retained UI prototype", 0xffffffff, false);
    add_box(scene, SCENE_DESCRIPTION, header, UI_LABEL,
        "Open View, Track actions, or a track's context menu.", 0xffd1e6e5, false);
    scene->view = add_box(scene, SCENE_VIEW_MENU, root, UI_MENU_TRIGGER, "View", PAPER, false);
    scene->actions = add_box(scene, SCENE_ACTIONS, root, UI_MENU_TRIGGER, "Track actions", PAPER, false);
    scene->table = add_box(scene, SCENE_TABLE, root, UI_GROUP, NULL, PAPER, true);
    add_box(scene, SCENE_TABLE_TITLE, scene->table, UI_LABEL, "Tracks", INK, false);
    scene->viewport = add_box(scene, SCENE_VIEWPORT, scene->table, UI_GROUP, NULL, 0, true);
    scene->rows = add(scene, scene->viewport, UI_GROUP, (UiRect){0}, NULL, 0, false);
    const char *names[] = {"Tempo", "Time Signature", "Marker", "Script", "Sequence", "Chord",
        "Wave", "Band", "Mute", "Parameter Control", "Segment Trigger", "Lyrics"};
    for (unsigned i = 0; i < SCENE_TRACKS; ++i) {
        scene->row_order[i] = i;
        char label[48];
        snprintf(label, sizeof(label), "%02u    %s", i + 1, names[i]);
        scene->tracks[i] = add(scene, scene->rows, UI_BUTTON, (UiRect){0}, label,
            i % 2 ? 0xffedf3f3 : PAPER, false);
    }

    scene->properties = add_box(scene, SCENE_PROPERTIES, root, UI_GROUP, NULL, PAPER, true);
    add_box(scene, SCENE_PROPERTIES_TITLE, scene->properties, UI_LABEL, "Properties", INK, false);
    scene->field = add_box(scene, SCENE_FIELD, scene->properties, UI_NATIVE_SLOT, NULL, 0, false);
    add_box(scene, SCENE_FIELD_HINT, scene->properties, UI_LABEL, "Native AppKit text field", MUTED, false);
    add_box(scene, SCENE_KEY_HINT, scene->properties, UI_LABEL, "Try Tab or use the arrow keys.", MUTED, false);
    add_box(scene, SCENE_ESCAPE_HINT, scene->properties, UI_LABEL, "Esc dismisses the topmost menu.", MUTED, false);
    scene->status = add_box(scene, SCENE_STATUS, root, UI_LABEL, "Ready", TEAL, false);

    scene->menu = add(scene, UI_NONE, UI_MENU, (UiRect){0, 0, 230, 100}, NULL, PAPER, true);
    add(scene, scene->menu, UI_MENU_ITEM, (UiRect){4, 4, 222, 30}, "Copy selection", PAPER, false);
    scene->paste = add(scene, scene->menu, UI_MENU_ITEM, (UiRect){4, 34, 222, 30}, "Paste options", PAPER, false);
    scene->disabled = add(scene, scene->menu, UI_MENU_ITEM, (UiRect){4, 64, 222, 30}, "Unavailable action", PAPER, false);
    ui_set_enabled(scene->ui, scene->disabled, false);
    scene->submenu = add(scene, UI_NONE, UI_MENU, (UiRect){0, 0, 230, 68}, NULL, PAPER, true);
    scene->merge = add(scene, scene->submenu, UI_MENU_ITEM, (UiRect){4, 4, 222, 30}, "Merge", PAPER, false);
    scene->overwrite = add(scene, scene->submenu, UI_MENU_ITEM, (UiRect){4, 34, 222, 30}, "Overwrite", PAPER, false);
    scene->view_menu = add(scene, UI_NONE, UI_MENU, (UiRect){0, 0, 230, 68}, NULL, PAPER, true);
    scene->first_track = add(scene, scene->view_menu, UI_MENU_ITEM, (UiRect){4, 4, 222, 30},
        "Scroll to first track", PAPER, false);
    scene->last_track = add(scene, scene->view_menu, UI_MENU_ITEM, (UiRect){4, 34, 222, 30},
        "Scroll to last track", PAPER, false);
    ui_link_menu(scene->ui, scene->view, scene->view_menu);
    ui_link_menu(scene->ui, scene->actions, scene->menu);
    ui_link_menu(scene->ui, scene->paste, scene->submenu);
    if (scene->valid && scene_resize(scene, width, height)) return true;
    scene_destroy(scene);
    return false;
}

void scene_destroy(Scene *scene)
{
    scene_layout_destroy(scene->layout);
    ui_destroy(scene->ui);
    *scene = (Scene){0};
}

static void position_rows(Scene *scene)
{
    const unsigned count = scene->project_tree ? SCENE_PROJECT_ROWS : SCENE_TRACKS;
    const float height = count * ROW_HEIGHT;
    const float scroll_limit = height - scene->viewport_bounds.height;
    if (scene->scroll > scroll_limit) scene->scroll = scroll_limit;
    if (scene->scroll < 0) scene->scroll = 0;
    ui_set_bounds(scene->ui, scene->rows,
        (UiRect){0, -scene->scroll, scene->viewport_bounds.width, height});
    for (unsigned i = 0; i < count; ++i)
        ui_set_bounds(scene->ui, scene->tracks[scene->row_order[i]],
            (UiRect){0, i * ROW_HEIGHT, scene->viewport_bounds.width, ROW_HEIGHT});
    ui_finish_layout(scene->ui);
}

static bool comes_before(unsigned left, unsigned right, SceneSort order)
{
    if (order == SCENE_SORT_SIZE && project_rows[left].bytes != project_rows[right].bytes)
        return project_rows[left].bytes < project_rows[right].bytes;
    return strcmp(project_rows[left].name, project_rows[right].name) < 0;
}

static void sort_project_rows(Scene *scene, SceneSort order)
{
    scene->sort = order;
    for (unsigned i = 0; i < SCENE_SORT_COUNT; ++i)
        ui_set_checked(scene->ui, scene->sort_choices[i], i == order);
    for (unsigned i = 1; i < SCENE_PROJECT_ROWS; ++i) {
        const unsigned row = scene->row_order[i];
        unsigned at = i;
        while (at && comes_before(row, scene->row_order[at - 1], order)) {
            scene->row_order[at] = scene->row_order[at - 1];
            --at;
        }
        scene->row_order[at] = row;
    }
    const UiId focused = ui_focus(scene->ui);
    for (unsigned i = 0; i < SCENE_PROJECT_ROWS; ++i) {
        if (scene->tracks[scene->row_order[i]] != focused) continue;
        const float top = i * ROW_HEIGHT;
        const float bottom = top + ROW_HEIGHT - scene->viewport_bounds.height;
        if (top < scene->scroll) scene->scroll = top;
        else if (bottom > scene->scroll) scene->scroll = bottom;
        break;
    }
    position_rows(scene);
}

static UiId add_project_panel(Scene *scene, const ProjectMenuRow *rows, UiId *items, size_t count)
{
    const UiId panel = add(scene, UI_NONE, UI_MENU, (UiRect){0}, NULL, PAPER, true);
    if (!panel) return UI_NONE;
    for (size_t i = 0; i < count; ++i) {
        const UiRole role = rows[i].english ? UI_MENU_ITEM : UI_MENU_SEPARATOR;
        items[i] = add(scene, panel, role, (UiRect){0}, rows[i].english, PAPER, false);
        if (!items[i]) return UI_NONE;
        if (rows[i].disabled) ui_set_enabled(scene->ui, items[i], false);
    }
    return panel;
}

float scene_project_menu_text_height(const char *label)
{
    /* Fixture labels use only ASCII plus the product's Japanese translations. */
    if (label)
        for (const unsigned char *byte = (const unsigned char *)label; *byte; ++byte)
            if (*byte >= 0x80) return 11;
    return 12;
}

static bool set_project_labels(Scene *scene, const ProjectMenuRow *rows, const UiId *items, size_t count)
{
    for (size_t i = 0; i < count; ++i) {
        const char *label = scene->project_japanese ? rows[i].japanese : rows[i].english;
        if (label && !ui_set_text(scene->ui, items[i], label)) return false;
    }
    return true;
}

static void layout_project_panel(Scene *scene, UiId panel, const ProjectMenuRow *rows, const UiId *items,
                                 size_t count, float width, float (*measure)(const char *, float))
{
    if (measure) {
        for (size_t i = 0; i < count; ++i) {
            const char *label = scene->project_japanese ? rows[i].japanese : rows[i].english;
            if (!label) continue;
            const float candidate = ceilf(measure(label, scene_project_menu_text_height(label))) + 39;
            if (candidate > width) width = candidate;
        }
    }
    float top = 1;
    for (size_t i = 0; i < count; ++i) {
        const float height = rows[i].english ? PROJECT_MENU_ROW_HEIGHT : PROJECT_MENU_SEPARATOR_HEIGHT;
        ui_set_bounds(scene->ui, items[i], (UiRect){1, top, width - 2, height});
        top += height;
    }
    ui_set_bounds(scene->ui, panel, (UiRect){0, 0, width, top + 1});
}

void scene_measure_project_menus(Scene *scene, float (*measure)(const char *, float))
{
    layout_project_panel(scene, scene->project_menu, project_menu_rows, scene->project_items, SCENE_PROJECT_ITEMS,
        measure ? 88 : scene->project_japanese ? 193 : 216, measure);
    layout_project_panel(scene, scene->sort_panel, project_sort_rows, scene->sort_choices, SCENE_SORT_COUNT,
        measure ? 0 : scene->project_japanese ? 124 : 97, measure);
    layout_project_panel(scene, scene->import_panel, project_import_rows, scene->import_items, SCENE_IMPORT_ITEMS,
        measure ? 0 : 360, measure);
}

bool scene_use_project_tree(Scene *scene, bool japanese)
{
    ui_close_menus(scene->ui);
    ui_cancel_pointer(scene->ui);
    if (!scene->project_tree) {
        scene->project_menu = add_project_panel(scene, project_menu_rows, scene->project_items, SCENE_PROJECT_ITEMS);
        scene->sort_panel = add_project_panel(scene, project_sort_rows, scene->sort_choices, SCENE_SORT_COUNT);
        scene->import_panel = add_project_panel(scene, project_import_rows, scene->import_items, SCENE_IMPORT_ITEMS);
        if (!scene->valid) return false;
        scene->sort_item = scene->project_items[PROJECT_SORT];
        scene->paste_item = scene->project_items[PROJECT_PASTE];
        ui_link_menu(scene->ui, scene->sort_item, scene->sort_panel);
        ui_link_menu(scene->ui, scene->project_items[PROJECT_IMPORT], scene->import_panel);
        for (unsigned i = SCENE_PROJECT_ROWS; i < SCENE_TRACKS; ++i) ui_set_visible(scene->ui, scene->tracks[i], false);
        for (unsigned i = 0; i < SCENE_PROJECT_ROWS; ++i)
            if (!ui_set_text(scene->ui, scene->tracks[i], project_rows[i].name)) return false;
        if (!ui_set_text(scene->ui, scene->boxes[SCENE_TABLE_TITLE], "Project Tree")) return false;
        scene->project_tree = true;
    }
    scene->project_japanese = japanese;
    if (!set_project_labels(scene, project_menu_rows, scene->project_items, SCENE_PROJECT_ITEMS)
        || !set_project_labels(scene, project_sort_rows, scene->sort_choices, SCENE_SORT_COUNT)
        || !set_project_labels(scene, project_import_rows, scene->import_items, SCENE_IMPORT_ITEMS)) return false;
    scene_measure_project_menus(scene, NULL);
    sort_project_rows(scene, SCENE_SORT_FILENAME);
    return ui_set_text(scene->ui, scene->status, "Sorted by filename");
}

UiId scene_replace_project_row(Scene *scene, UiId id)
{
    if (!scene->project_tree || !id) return UI_NONE;
    for (unsigned i = 0; i < SCENE_PROJECT_ROWS; ++i) {
        if (scene->tracks[i] != id) continue;
        const UiId replacement = add(scene, scene->rows, UI_BUTTON, (UiRect){0}, project_rows[i].name,
            i % 2 ? 0xffedf3f3 : PAPER, false);
        if (!replacement) return UI_NONE;
        ui_remove(scene->ui, id);
        scene->tracks[i] = replacement;
        position_rows(scene);
        return replacement;
    }
    return UI_NONE;
}

bool scene_resize(Scene *scene, float width, float height)
{
    if (scene->width > 0 && scene->width == width && scene->height == height) return true;

    SceneGeometry geometry;
    if (!scene_layout_arrange(scene->layout, width, height, &geometry)) return false;
    scene->width = width;
    scene->height = height;
    ui_resize(scene->ui, width, height);

    /* The Clay tree may have layout-only containers. Convert to retained-tree parent coordinates. */
    static const SceneBox parent[SCENE_BOX_COUNT] = {
        [SCENE_TITLE] = SCENE_HEADER, [SCENE_DESCRIPTION] = SCENE_HEADER,
        [SCENE_TABLE_TITLE] = SCENE_TABLE, [SCENE_VIEWPORT] = SCENE_TABLE,
        [SCENE_PROPERTIES_TITLE] = SCENE_PROPERTIES, [SCENE_FIELD] = SCENE_PROPERTIES,
        [SCENE_FIELD_HINT] = SCENE_PROPERTIES, [SCENE_KEY_HINT] = SCENE_PROPERTIES,
        [SCENE_ESCAPE_HINT] = SCENE_PROPERTIES,
    };
    for (SceneBox box = SCENE_ROOT; box < SCENE_BOX_COUNT; ++box) {
        const UiRect container = geometry.bounds[parent[box]];
        UiRect bounds = geometry.bounds[box];
        if (box != SCENE_ROOT) {
            bounds.x -= container.x;
            bounds.y -= container.y;
        }
        ui_set_bounds(scene->ui, scene->boxes[box], bounds);
    }

    scene->viewport_bounds = geometry.bounds[SCENE_VIEWPORT];
    position_rows(scene);
    return true;
}

void scene_scroll(Scene *scene, float points)
{
    if (ui_popup_count(scene->ui)) return;
    scene->scroll += points;
    position_rows(scene);
}

static bool is_track(const Scene *scene, UiId target)
{
    for (unsigned i = 0; i < (scene->project_tree ? SCENE_PROJECT_ROWS : SCENE_TRACKS); ++i)
        if (target == scene->tracks[i]) return true;
    return false;
}

bool scene_context_menu(Scene *scene, float x, float y)
{
    const UiId target = ui_hit(scene->ui, x, y);
    return is_track(scene, target) && ui_context_menu(scene->ui, target,
        scene->project_tree ? scene->project_menu : scene->menu, x, y);
}

bool scene_keyboard_context_menu(Scene *scene)
{
    const UiId target = ui_focus(scene->ui);
    return !ui_popup_count(scene->ui) && is_track(scene, target)
        && ui_context_menu_at_owner(scene->ui, target, scene->project_tree ? scene->project_menu : scene->menu);
}

void scene_perform(Scene *scene, UiId activated)
{
    if (!activated) return;
    if (scene->project_tree) {
        for (unsigned i = 0; i < SCENE_SORT_COUNT; ++i) {
            if (activated != scene->sort_choices[i]) continue;
            static const char *status[] = {"Sorted by filename", "Sorted by file type", "Sorted by file size"};
            sort_project_rows(scene, (SceneSort)i);
            ui_set_text(scene->ui, scene->status, status[i]);
            return;
        }
    }
    if (activated == scene->first_track || activated == scene->last_track) {
        scene->scroll = activated == scene->first_track ? 0 : SCENE_TRACKS * ROW_HEIGHT;
        position_rows(scene);
        ui_set_text(scene->ui, scene->status, activated == scene->first_track ? "First track shown" : "Last track shown");
        return;
    }
    const char *label = activated == scene->merge ? "Merge selected" :
        activated == scene->overwrite ? "Overwrite selected" : "Selection activated";
    ui_set_text(scene->ui, scene->status, label);
}

static void frame_box(const ScenePainter *painter, const UiEntry *entry, uint32_t outline, uint32_t fill)
{
    const UiRect r = entry->bounds;
    painter->fill(painter->context, r, entry->clip, outline);
    painter->fill(painter->context, (UiRect){r.x + 1, r.y + 1, r.width - 2, r.height - 2}, entry->clip, fill);
}

void scene_paint(const UiFrame *frame, bool overlay, const ScenePainter *painter)
{
    for (size_t i = 0; i < frame->count; ++i) {
        const UiEntry *entry = &frame->entries[i];
        if ((entry->layer != 0) != overlay || entry->role == UI_NATIVE_SLOT) continue;
        const UiRect r = entry->bounds;
        if (entry->role == UI_GROUP && entry->background)
            painter->fill(painter->context, r, entry->clip, entry->background);
        if (entry->role == UI_MENU) frame_box(painter, entry, MUTED, PAPER);
        if (entry->role == UI_BUTTON || entry->role == UI_MENU_TRIGGER || entry->role == UI_MENU_ITEM) {
            uint32_t fill = entry->background;
            if (entry->focused || entry->hovered) fill = ACTIVE;
            if (entry->pressed) fill = 0xffa4d5cf;
            if (entry->role == UI_MENU_TRIGGER || entry->focused) {
                frame_box(painter, entry, entry->focused ? TEAL : LINE, fill);
            } else {
                painter->fill(painter->context, r, entry->clip, fill);
            }
        }
        if (entry->text) {
            const float size = r.height == 33 ? 25 : 13;
            const float inset = entry->role == UI_LABEL ? 0 : 12;
            const uint32_t color = entry->role == UI_LABEL ? entry->background : entry->enabled ? INK : MUTED;
            painter->text(painter->context, (UiRect){r.x + inset, r.y, r.width - inset, r.height},
                          entry->clip, entry->text, size, color);
            if (entry->checked) {
                const float y = r.y + r.height * 0.5f;
                for (int step = 0; step < 6; ++step)
                    painter->fill(painter->context, (UiRect){r.x + 3 + step, y + (step < 2 ? step : 4 - step), 1, 2},
                        entry->clip, color);
            }
        }
        if (entry->opens_menu)
            painter->text(painter->context, (UiRect){r.x + r.width - 20, r.y, 16, r.height},
                          entry->clip, entry->layer ? ">" : "v", 13, TEAL);
    }
}
