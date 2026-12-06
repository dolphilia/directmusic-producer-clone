#include "scene.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #condition); exit(EXIT_FAILURE); \
} } while (0)

typedef struct {
    const char *text[UI_NODE_LIMIT];
    UiRect clip[UI_NODE_LIMIT];
    size_t count;
} Recording;

static void ignore_fill(void *context, UiRect bounds, UiRect clip, uint32_t argb)
{
    (void)context;
    (void)bounds;
    (void)clip;
    (void)argb;
}

static void record_text(void *context, UiRect bounds, UiRect clip, const char *text, float size, uint32_t argb)
{
    (void)bounds;
    (void)size;
    (void)argb;
    Recording *recording = context;
    CHECK(recording->count < UI_NODE_LIMIT);
    recording->clip[recording->count] = clip;
    recording->text[recording->count++] = text;
}

static UiEntry entry(Ui *ui, UiId id)
{
    UiFrame frame;
    ui_frame(ui, &frame);
    for (size_t i = 0; i < frame.count; ++i)
        if (frame.entries[i].id == id) return frame.entries[i];
    return (UiEntry){0};
}

static UiId click(Ui *ui, float x, float y)
{
    CHECK(ui_pointer(ui, UI_PRESS, x, y) == UI_NONE);
    return ui_pointer(ui, UI_RELEASE, x, y);
}

static void open_menus(Scene *scene)
{
    Ui *ui = scene->ui;
    CHECK(click(ui, 208, 116) == UI_NONE);
    CHECK(ui_popup_count(ui) == 1);
    ui_key(ui, UI_DOWN);
    CHECK(ui_focus(ui) == scene->paste);
    ui_key(ui, UI_RIGHT);
    CHECK(ui_popup_count(ui) == 2);
    CHECK(ui_focus(ui) == scene->merge);
}

static UiId click_entry(Ui *ui, UiId id)
{
    const UiEntry item = entry(ui, id);
    CHECK(item.id);
    return click(ui, item.clip.x + item.clip.width / 2, item.clip.y + item.clip.height / 2);
}

static void check_workspace_menus(void)
{
    Scene scene;
    CHECK(scene_create(&scene, 900, 540));
    Ui *ui = scene.ui;
    open_menus(&scene);
    CHECK(click_entry(ui, scene.view) == UI_NONE);
    CHECK(ui_popup_count(ui) == 1 && ui_focus(ui) == scene.first_track);
    CHECK(entry(ui, scene.view_menu).layer == 1);
    CHECK(!entry(ui, scene.menu).id && !entry(ui, scene.submenu).id);
    CHECK(click_entry(ui, scene.actions) == UI_NONE);
    CHECK(ui_popup_count(ui) == 1 && entry(ui, scene.menu).layer == 1);
    CHECK(!entry(ui, scene.view_menu).id);
    CHECK(click_entry(ui, scene.actions) == UI_NONE);
    CHECK(ui_popup_count(ui) == 0 && ui_focus(ui) == scene.actions);

    CHECK(scene_resize(&scene, 640, 460));
    CHECK(click_entry(ui, scene.view) == UI_NONE);
    scene_perform(&scene, click_entry(ui, scene.last_track));
    CHECK(strcmp(entry(ui, scene.status).text, "Last track shown") == 0);
    CHECK(!entry(ui, scene.tracks[0]).id);

    const UiId last_track = scene.tracks[SCENE_TRACKS - 1];
    const UiRect last = entry(ui, last_track).clip;
    const float right = last.x + last.width - 1, bottom = last.y + last.height - 1;
    CHECK(ui_hit(ui, right, bottom) == last_track);
    CHECK(scene_context_menu(&scene, right, bottom));
    const UiEntry menu = entry(ui, scene.menu);
    CHECK(menu.bounds.x + menu.bounds.width == 640 && menu.bounds.y + menu.bounds.height <= 460);
    ui_key(ui, UI_DOWN);
    ui_key(ui, UI_RIGHT);
    const UiEntry submenu = entry(ui, scene.submenu);
    CHECK(submenu.layer == 2 && submenu.bounds.x < menu.bounds.x);
    CHECK(submenu.bounds.width == submenu.clip.width && submenu.bounds.height == submenu.clip.height);
    ui_key(ui, UI_ESCAPE);
    CHECK(ui_popup_count(ui) == 1 && ui_focus(ui) == scene.paste);
    ui_key(ui, UI_ESCAPE);
    CHECK(ui_popup_count(ui) == 0 && ui_focus(ui) == last_track);
    CHECK(scene_keyboard_context_menu(&scene));
    CHECK(entry(ui, scene.menu).bounds.x == entry(ui, last_track).bounds.x);
    CHECK(entry(ui, scene.menu).bounds.y < last.y);
    ui_close_menus(ui);

    CHECK(click_entry(ui, scene.view) == UI_NONE);
    scene_perform(&scene, click_entry(ui, scene.first_track));
    CHECK(scene_resize(&scene, 900, 540));
    CHECK(click_entry(ui, scene.tracks[5]) == scene.tracks[5]);
    CHECK(scene_keyboard_context_menu(&scene));
    ui_key(ui, UI_DOWN);
    ui_key(ui, UI_RIGHT);
    CHECK(ui_popup_count(ui) == 2);
    CHECK(scene_resize(&scene, 640, 460));
    CHECK(!entry(ui, scene.tracks[5]).id && ui_popup_count(ui) == 0);
    CHECK(ui_focus(ui) == UI_NONE && ui_key(ui, UI_ENTER) == UI_NONE);
    const UiRect first = entry(ui, scene.tracks[0]).clip;
    CHECK(ui_hit(ui, first.x + 2, first.y + 2) == scene.tracks[0]);
    scene_destroy(&scene);
}

static void check_project_sort(void)
{
    Scene scene;
    CHECK(scene_create(&scene, 900, 540));
    CHECK(scene_use_project_tree(&scene, false));
    Ui *ui = scene.ui;
    const unsigned names[] = {0, 6, 4, 5, 1, 3, 2};
    UiId selected = scene.tracks[6];
    for (unsigned i = 0; i < SCENE_PROJECT_ROWS; ++i) CHECK(scene.row_order[i] == names[i]);
    CHECK(click_entry(ui, selected) == selected && scene_keyboard_context_menu(&scene));
    for (unsigned i = 0; i < SCENE_PROJECT_ITEMS && ui_focus(ui) != scene.sort_item; ++i)
        ui_key(ui, UI_DOWN);
    CHECK(ui_focus(ui) == scene.sort_item);
    ui_key(ui, UI_RIGHT);
    CHECK(ui_popup_count(ui) == 2 && entry(ui, scene.sort_choices[SCENE_SORT_FILENAME]).checked);
    ui_key(ui, UI_DOWN);
    ui_key(ui, UI_DOWN);
    scene_perform(&scene, ui_key(ui, UI_ENTER));
    CHECK(scene.sort == SCENE_SORT_SIZE && ui_focus(ui) == selected);
    for (unsigned i = 0; i < SCENE_PROJECT_ROWS; ++i) CHECK(scene.row_order[i] == i);
    CHECK(scene_keyboard_context_menu(&scene));
    for (unsigned i = 0; i < SCENE_PROJECT_ITEMS && ui_focus(ui) != scene.sort_item; ++i)
        ui_key(ui, UI_DOWN);
    ui_key(ui, UI_RIGHT);
    CHECK(entry(ui, scene.sort_choices[SCENE_SORT_SIZE]).checked);
    scene_perform(&scene, ui_key(ui, UI_ENTER));
    CHECK(scene.sort == SCENE_SORT_FILENAME && ui_focus(ui) == selected);
    for (unsigned i = 0; i < SCENE_PROJECT_ROWS; ++i) CHECK(scene.row_order[i] == names[i]);

    CHECK(scene_use_project_tree(&scene, true));
    const UiId item = scene.sort_choices[SCENE_SORT_SIZE];
    uint64_t previous_generation = 0;
    for (unsigned i = 0; i < 128; ++i) {
        CHECK(click_entry(ui, selected) == selected && scene_keyboard_context_menu(&scene));
        for (unsigned j = 0; j < SCENE_PROJECT_ITEMS && ui_focus(ui) != scene.sort_item; ++j)
            ui_key(ui, UI_DOWN);
        ui_key(ui, UI_RIGHT);
        const UiEntry choice = entry(ui, item);
        CHECK(choice.id && strcmp(choice.text, "ファイルサイズ順") == 0);
        CHECK(choice.popup_generation > previous_generation);
        previous_generation = choice.popup_generation;
        CHECK(ui_pointer(ui, UI_PRESS, choice.clip.x + 2, choice.clip.y + 2) == UI_NONE);
        const UiId old = selected;
        selected = scene_replace_project_row(&scene, old);
        CHECK(selected > old && !entry(ui, old).id);
        CHECK(!ui_set_text(ui, old, "expired") && !ui_context_menu_at_owner(ui, old, scene.project_menu));
        CHECK(ui_popup_count(ui) == 0 && ui_focus(ui) == UI_NONE);
        CHECK(ui_pointer(ui, UI_RELEASE, choice.clip.x + 2, choice.clip.y + 2) == UI_NONE);
        CHECK(ui_key(ui, UI_ENTER) == UI_NONE && scene.sort == SCENE_SORT_FILENAME);
    }
    scene_destroy(&scene);
}

static void check_live_node_limit(void)
{
    Ui *ui = ui_create(20, 20);
    CHECK(ui);
    const UiId root = ui_add(ui, (UiNode){UI_NONE, UI_GROUP, {0, 0, 20, 20}, NULL, 0, true});
    const UiId row = ui_add(ui, (UiNode){root, UI_BUTTON, {0, 0, 20, 20}, "Target", 0, false});
    const UiId menu = ui_add(ui, (UiNode){UI_NONE, UI_MENU, {0, 0, 20, 20}, NULL, 0, true});
    const UiId leaf = ui_add(ui, (UiNode){menu, UI_MENU_ITEM, {0, 0, 20, 20}, "Sort", 0, false});
    UiId last = leaf;
    for (unsigned i = 4; i < UI_NODE_LIMIT; ++i) {
        last = ui_add(ui, (UiNode){root, UI_LABEL, {0, 0, 1, 1}, "Live", 0, false});
        CHECK(last);
    }
    const UiNode extra = {root, UI_LABEL, {0, 0, 1, 1}, "Extra", 0, false};
    CHECK(ui_context_menu_at_owner(ui, row, menu));
    CHECK(ui_add(ui, extra) == UI_NONE && ui_focus(ui) == leaf && ui_popup_count(ui) == 1);
    ui_remove(ui, last);
    CHECK(ui_add(ui, extra) > last && !ui_set_text(ui, last, "expired"));
    CHECK(ui_key(ui, UI_ENTER) == leaf && ui_focus(ui) == row);
    ui_destroy(ui);
}

int main(void)
{
    Scene scene;
    CHECK(scene_create(&scene, 820, 540));
    Ui *ui = scene.ui;
    CHECK(ui_hit(ui, 550, 216) == scene.field);
    open_menus(&scene);

    /* Draw and hit-test the same item where it crosses an underlying native slot. */
    CHECK(ui_hit(ui, 550, 216) == scene.overwrite);
    CHECK(ui_hit(ui, 42, 216) == UI_NONE);
    Recording recorded = {0};
    const ScenePainter painter = { &recorded, ignore_fill, record_text };
    UiFrame frame;
    ui_frame(ui, &frame);
    scene_paint(&frame, false, &painter);
    CHECK(strcmp(recorded.text[recorded.count - 1], "Ready") == 0);
    const size_t content_count = recorded.count;
    scene_paint(&frame, true, &painter);
    CHECK(strcmp(recorded.text[content_count], "Copy selection") == 0);
    CHECK(strcmp(recorded.text[recorded.count - 1], "Overwrite") == 0);
    CHECK(ui_contains(recorded.clip[recorded.count - 1], 550, 216));

    ui_key(ui, UI_ESCAPE);
    CHECK(ui_popup_count(ui) == 1 && ui_focus(ui) == scene.paste);
    ui_key(ui, UI_ESCAPE);
    CHECK(ui_popup_count(ui) == 0 && ui_focus(ui) == scene.actions);
    CHECK(ui_hit(ui, 550, 216) == scene.field);

    open_menus(&scene);
    scene_perform(&scene, click(ui, 550, 216));
    CHECK(strcmp(entry(ui, scene.status).text, "Overwrite selected") == 0);
    CHECK(ui_popup_count(ui) == 0 && ui_focus(ui) == scene.actions);

    /* Clay reflows the same nodes while the retained popup stack stays open. */
    const UiRect wide_actions = entry(ui, scene.actions).bounds;
    const UiRect wide_field = entry(ui, scene.field).bounds;
    const UiRect wide_table = entry(ui, scene.table).bounds;
    CHECK(wide_table.x + wide_table.width < entry(ui, scene.properties).bounds.x);
    open_menus(&scene);
    CHECK(scene_resize(&scene, 640, 460));
    const UiRect narrow_actions = entry(ui, scene.actions).bounds;
    const UiRect narrow_field = entry(ui, scene.field).bounds;
    const UiRect narrow_table = entry(ui, scene.table).bounds;
    const UiRect narrow_properties = entry(ui, scene.properties).bounds;
    CHECK(narrow_properties.x == narrow_table.x);
    CHECK(narrow_properties.y + narrow_properties.height < narrow_table.y);
    CHECK(narrow_field.x < wide_field.x && narrow_field.width > wide_field.width);
    CHECK(narrow_actions.x > wide_actions.x);
    CHECK(ui_popup_count(ui) == 2 && ui_focus(ui) == scene.merge);
    CHECK(strcmp(entry(ui, scene.status).text, "Overwrite selected") == 0);

    const UiRect narrow_item = entry(ui, scene.overwrite).clip;
    const float moved_x = narrow_item.x + narrow_item.width / 2;
    const float moved_y = narrow_item.y + narrow_item.height / 2;
    CHECK(ui_contains(narrow_field, moved_x, moved_y));
    CHECK(ui_hit(ui, moved_x, moved_y) == scene.overwrite);
    recorded.count = 0;
    ui_frame(ui, &frame);
    scene_paint(&frame, true, &painter);
    CHECK(strcmp(recorded.text[recorded.count - 1], "Overwrite") == 0);
    CHECK(ui_contains(recorded.clip[recorded.count - 1], moved_x, moved_y));

    ui_key(ui, UI_ESCAPE);
    CHECK(ui_popup_count(ui) == 1 && ui_focus(ui) == scene.paste);
    ui_key(ui, UI_ESCAPE);
    CHECK(ui_popup_count(ui) == 0 && ui_focus(ui) == scene.actions);
    CHECK(ui_hit(ui, moved_x, moved_y) == scene.field);
    CHECK(scene_resize(&scene, 820, 540));
    CHECK(entry(ui, scene.field).bounds.x == wide_field.x);
    CHECK(entry(ui, scene.actions).bounds.x == wide_actions.x);

    click(ui, 208, 116);
    const UiEntry disabled = entry(ui, scene.disabled);
    CHECK(!disabled.enabled && click(ui, disabled.bounds.x + 4, disabled.bounds.y + 4) == UI_NONE);
    CHECK(ui_popup_count(ui) == 1);
    CHECK(click(ui, 42, 216) == UI_NONE);
    CHECK(ui_popup_count(ui) == 0);

    scene_scroll(&scene, 16);
    const UiEntry clipped = entry(ui, scene.tracks[0]);
    CHECK(clipped.clip.y > clipped.bounds.y);
    CHECK(ui_hit(ui, 42, clipped.clip.y - 1) != scene.tracks[0]);
    CHECK(scene_context_menu(&scene, 42, clipped.clip.y + 1));
    const UiEntry menu = entry(ui, scene.menu);
    CHECK(menu.layer == 1 && menu.clip.width == menu.bounds.width);
    ui_remove(ui, scene.table);
    CHECK(ui_popup_count(ui) == 0 && ui_focus(ui) == UI_NONE);
    CHECK(ui_key(ui, UI_ENTER) == UI_NONE);
    CHECK(!entry(ui, scene.tracks[0]).id);

    open_menus(&scene);
    CHECK(scene_resize(&scene, 410, 410));
    const UiEntry flipped = entry(ui, scene.submenu);
    CHECK(flipped.bounds.x < entry(ui, scene.paste).bounds.x);
    CHECK(flipped.clip.width == flipped.bounds.width);
    ui_set_visible(ui, scene.actions, false);
    CHECK(ui_popup_count(ui) == 0);
    CHECK(ui_key(ui, UI_ENTER) == UI_NONE);

    scene_destroy(&scene);
    check_workspace_menus();
    check_project_sort();
    check_live_node_limit();
    puts("Passed: Clay reflow, command order, clipping, menu handoff, keyboard and popup lifetime.");
    return EXIT_SUCCESS;
}
