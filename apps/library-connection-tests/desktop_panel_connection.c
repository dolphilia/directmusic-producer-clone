#include "check.h"
#include "desktop_panel_model.h"

#include <accessibilitybridge/macos.h>
#include <libcocoa/canvas.h>
#include <libcocoa/interface.h>
#include <libcocoa/views.h>
#include <libcocoa/windows.h>
#include <string.h>
#include <uisurface/macos.h>
#include <windowhost/macos.h>

typedef struct {
    wh_context *windows;
    wh_window *parent, *panel;
    libcocoa_ref canvas;
    ab_macos *accessibility;
    panel_model model;
    bool self_test, self_test_passed, quitting, use_accesskit;
    unsigned closes, panel_closed_at, parent_closed_at;
} connection;

static void labels(void *opaque, libcocoa_drawing_ref drawing, libcocoa_drawing_rect dirty)
{
    const connection *app = opaque;
    if (!app->model.tree) return;
    libcocoa_drawing_begin(drawing, dirty, 0, 1);
    libcocoa_drawing_text((libcocoa_drawing_rect){16, 12, 350, 30}, "Project Tree", NULL, 20, 0xff182637, false);
    for (size_t i = 0; i < ab_count(app->model.tree); ++i) {
        const ab_node *node = ab_node_at(app->model.tree, i);
        if (node->id == WORKSPACE || node->id == TREE || node->role == AB_MENU || !ab_visible(app->model.tree, node->id)) continue;
        const ab_rect b = node->bounds;
        libcocoa_drawing_text((libcocoa_drawing_rect){b.x + 8, b.y, b.width - 16, b.height},
            node->name, NULL, 14, node->state & AB_DISABLED ? 0xff616974 : 0xff182637, false);
        if (node->state & AB_CHECKED)
            libcocoa_drawing_text((libcocoa_drawing_rect){b.x + b.width - 27, b.y, 21, b.height},
                                  "✓", NULL, 15, 0xff174981, true);
    }
    libcocoa_drawing_end(drawing);
}

static void canvas_focus(void *opaque, bool focused)
{
    connection *app = opaque;
    ab_macos_focus(app->accessibility, focused);
}

static void redraw_labels(void *opaque)
{
    connection *app = opaque;
    libcocoa_canvas_redraw(app->canvas);
}

static void pointer(void *opaque, libcocoa_pointer_event event, double x, double y)
{
    connection *app = opaque;
    if (event == LIBCOCOA_POINTER_DOWN || event == LIBCOCOA_POINTER_UP)
        panel_model_pointer(&app->model, event == LIBCOCOA_POINTER_DOWN, x, y);
}

static bool key(void *opaque, libcocoa_key code, bool down, bool shift, bool modified, bool repeat)
{
    (void)shift;
    connection *app = opaque;
    const panel_key keys[] = {
        [LIBCOCOA_KEY_TAB] = PANEL_KEY_TAB, [LIBCOCOA_KEY_SPACE] = PANEL_KEY_SPACE,
        [LIBCOCOA_KEY_ENTER] = PANEL_KEY_ENTER, [LIBCOCOA_KEY_ESCAPE] = PANEL_KEY_ESCAPE,
        [LIBCOCOA_KEY_LEFT] = PANEL_KEY_LEFT, [LIBCOCOA_KEY_RIGHT] = PANEL_KEY_RIGHT,
        [LIBCOCOA_KEY_UP] = PANEL_KEY_UP, [LIBCOCOA_KEY_DOWN] = PANEL_KEY_DOWN,
    };
    return down && !modified && !repeat && (unsigned)code < sizeof(keys) / sizeof(*keys)
        && panel_model_key(&app->model, keys[code]);
}

static void disconnect_panel(connection *app)
{
    if (app->accessibility) CHECK(ab_macos_detach(app->accessibility) == AB_OK);
    app->accessibility = NULL;
    if (app->canvas) {
        libcocoa_canvas_invalidate(app->canvas);
        libcocoa_view_detach(app->canvas);
        libcocoa_release(app->canvas);
    }
    app->canvas = NULL;
    panel_model_close(&app->model);
}

static void focus_parent(void *opaque)
{
    connection *app = opaque;
    if (!app->quitting) CHECK(wh_window_request_focus(app->parent) == WH_OK);
}

static void window_event(wh_window *window, const wh_event *event, void *opaque)
{
    connection *app = opaque;
    if (event->kind == WH_CLOSE_REQUESTED) {
        if (window == app->parent) app->quitting = true;
        disconnect_panel(app);
        CHECK(wh_window_resolve_close(window, event->state.pending_close, WH_CLOSE_ACCEPT) == WH_OK);
    } else if (event->kind == WH_CLOSED) {
        if (window == app->panel) {
            app->panel_closed_at = ++app->closes;
            if (!app->quitting) libcocoa_enqueue_main(focus_parent, app);
        } else {
            app->parent_closed_at = ++app->closes;
            if (!app->self_test) libcocoa_enqueue_main(libcocoa_application_terminate, NULL);
        }
    }
}

static void show_panel(void *opaque)
{
    connection *app = opaque;
    if (app->panel && !app->canvas) {
        CHECK(wh_window_destroy(app->panel) == WH_OK);
        app->panel = NULL;
    }
    if (!app->panel) {
        const wh_window_options options = {"Floating Project Tree", 420, 296, app->parent, window_event, app};
        CHECK(wh_window_create(app->windows, &options, &app->panel) == WH_OK);
        libcocoa_ref panel = wh_macos_window(app->panel);
        libcocoa_ref host = wh_macos_content_view(app->panel);
        const libcocoa_canvas_callbacks callbacks = {.draw = labels, .pointer = pointer, .key = key, .focus = canvas_focus};
        app->canvas = libcocoa_canvas_create(options.width, options.height, &callbacks, app);
        CHECK(app->canvas);
        panel_model_open(&app->model, redraw_labels, app);
        libcocoa_canvas_set_opaque(app->canvas, false);
        libcocoa_view_attach_fill(app->canvas, host);
        const uisurface_macos_options surface_options = {0xeef2f6, panel_model_geometry, &app->model};
        CHECK(uisurface_macos_attach(app->model.surface, host, &surface_options) == UISURFACE_OK);
        app->accessibility = app->use_accesskit ? ab_macos_attach(app->model.tree, app->canvas, false)
                                               : ab_macos_attach_canvas(app->model.tree, app->canvas, false);
        CHECK(app->accessibility);
        libcocoa_window_minimum(panel, options.width, options.height);
        libcocoa_window_place(panel, wh_macos_window(app->parent), -32, -16);
    }
    CHECK(wh_window_set_shown(app->panel, true) == WH_OK);
    libcocoa_canvas_take_focus(app->canvas);
    CHECK(wh_window_request_focus(app->panel) == WH_OK);
    ab_macos_focus(app->accessibility, libcocoa_canvas_focused(app->canvas));
}

static void patch_panel(void *opaque)
{
    connection *app = opaque;
    panel_model_patch(&app->model);
}

static void quit(void *opaque)
{
    connection *app = opaque;
    CHECK(wh_window_request_close(app->parent, NULL) == WH_OK);
}

static wh_state state(wh_window *window)
{
    wh_state value;
    CHECK(wh_window_get_state(window, &value) == WH_OK);
    return value;
}

static void wait_focus(wh_window *window, const char *operation)
{
    for (unsigned retry = 0; !state(window).focused && retry < 60; ++retry)
        libcocoa_run_loop_step(0.05);
    const wh_state current = state(window);
    if (!current.focused) {
        libcocoa_ref native = wh_macos_window(window);
        fprintf(stderr, "%s: shown=%d, visible=%d, key=%d\n", operation, current.shown,
                libcocoa_window_visible(native), libcocoa_window_is_key(native));
    }
    CHECK(current.focused);
}

static uisurface_macos_stats presentation(connection *app, uint64_t after)
{
    uisurface_macos_stats stats;
    for (unsigned retry = 0; retry < 60; ++retry) {
        CHECK(uisurface_macos_get_stats(app->model.surface, &stats));
        if (stats.presentations > after) return stats;
        libcocoa_run_loop_step(0.05);
    }
    CHECK(stats.presentations > after);
    return stats;
}

static void verify_patch(connection *app)
{
    uisurface_image image;
    CHECK(uisurface_get_image(app->model.surface, &image));
    uint8_t *before = malloc(image.size);
    CHECK(before);
    memcpy(before, image.rgba, image.size);
    const uisurface_metrics m = uisurface_get_metrics(app->model.surface);
    const uint64_t presentations = presentation(app, 0).presentations;
    uisurface_pixels rect;
    CHECK(uisurface_project(app->model.surface, panel_swatch_rect, &rect) == UISURFACE_OK);
    (void)uisurface_take_damage(app->model.surface, &(uisurface_pixels){0});
    patch_panel(app);
    CHECK(uisurface_get_image(app->model.surface, &image));
    for (uint32_t y = 0; y < m.pixel_height; ++y) {
        for (uint32_t x = 0; x < m.pixel_width; ++x) {
            const size_t offset = y * image.stride + x * 4;
            const bool inside = x >= rect.x && x < rect.x + rect.width && y >= rect.y && y < rect.y + rect.height;
            CHECK((memcmp(before + offset, image.rgba + offset, 4) != 0) == inside);
        }
    }
    free(before);
    const uisurface_macos_stats stats = presentation(app, presentations);
    CHECK(stats.last_presented.x == rect.x && stats.last_presented.y == rect.y &&
          stats.last_presented.width == rect.width && stats.last_presented.height == rect.height);
    printf("Scale %.2f: %u x %u px patch, surrounding pixels retained\n", m.scale, rect.width, rect.height);
}

static void self_test(void *opaque)
{
    connection *app = opaque;
    wait_focus(app->panel, "Focus the panel after launching the app");
    verify_patch(app);
    const uint64_t before_repaint = presentation(app, 0).presentations;
    uisurface_repaint(app->model.surface);
    const uisurface_macos_stats replay = presentation(app, before_repaint);
    CHECK(replay.last_presented.width == uisurface_get_metrics(app->model.surface).pixel_width);
    CHECK(replay.last_presented.height == uisurface_get_metrics(app->model.surface).pixel_height);
    CHECK(ab_request(app->model.tree, PROJECT, AB_SHOW_MENU) == AB_OK);
    CHECK(ab_visible(app->model.tree, UNAVAILABLE));
    CHECK(ab_request(app->model.tree, UNAVAILABLE, AB_PRESS) == AB_REJECTED);
    CHECK(ab_find(app->model.tree, DETAILS)->state & AB_CHECKED);
    CHECK(ab_request(app->model.tree, DETAILS, AB_PRESS) == AB_OK);
    CHECK(ab_request(app->model.tree, OPEN_MENU, AB_PRESS) == AB_OK);
    CHECK(!(ab_find(app->model.tree, DETAILS)->state & AB_CHECKED));
    CHECK(ab_request(app->model.tree, SORT, AB_PRESS) == AB_OK && ab_focus(app->model.tree) == BY_NAME);
    CHECK(key(app, LIBCOCOA_KEY_ESCAPE, true, false, false, false) && ab_focus(app->model.tree) == SORT);
    CHECK(key(app, LIBCOCOA_KEY_ESCAPE, true, false, false, false) && ab_focus(app->model.tree) == PROJECT);

    const uisurface_metrics before = uisurface_get_metrics(app->model.surface);
    CHECK(wh_window_set_content_size(app->panel, before.width + 24, before.height + 8) == WH_OK);
    const uisurface_metrics resized = uisurface_get_metrics(app->model.surface);
    CHECK(resized.generation > before.generation && resized.pixel_width > before.pixel_width);
    CHECK(ab_find(app->model.tree, WORKSPACE)->bounds.width == resized.width);

    libcocoa_ref owner = wh_macos_window(app->parent);
    CHECK(wh_window_request_focus(app->parent) == WH_OK);
    wait_focus(app->parent, "Focus the parent before minimizing");
    libcocoa_window_set_minimized(owner, true);
    for (unsigned retry = 0; !state(app->parent).minimized && retry < 60; ++retry)
        libcocoa_run_loop_step(0.05);
    CHECK(state(app->parent).minimized && !state(app->panel).shown);
    CHECK(!libcocoa_window_visible(wh_macos_window(app->panel)));
    libcocoa_window_set_minimized(owner, false);
    for (unsigned retry = 0; state(app->parent).minimized && retry < 60; ++retry)
        libcocoa_run_loop_step(0.05);
    CHECK(!state(app->parent).minimized && state(app->panel).shown);
    CHECK(libcocoa_window_parent(wh_macos_window(app->panel)) == owner);
    CHECK(libcocoa_window_visible(wh_macos_window(app->panel)));

    show_panel(app);
    wait_focus(app->panel, "Focus the panel after restoring the parent");
    CHECK(wh_window_request_close(app->panel, NULL) == WH_OK);
    CHECK(state(app->panel).closed && !app->model.surface && !app->model.tree);
    wait_focus(app->parent, "Return focus to the parent after closing the panel");
    show_panel(app);
    wait_focus(app->panel, "Focus the reopened panel");
    CHECK(ab_focus(app->model.tree) == PROJECT && state(app->panel).shown);
    quit(app);
    CHECK(state(app->panel).closed && state(app->parent).closed);
    CHECK(app->panel_closed_at < app->parent_closed_at);
    app->self_test_passed = true;
    libcocoa_application_terminate(NULL);
}

static void start(void *opaque)
{
    connection *app = opaque;
    CHECK(wh_context_create(&app->windows) == WH_OK);
    const wh_window_options options = {"Desktop Platform Connection", 412, 220, NULL, window_event, app};
    CHECK(wh_window_create(app->windows, &options, &app->parent) == WH_OK);
    libcocoa_ref owner = wh_macos_window(app->parent);
    const libcocoa_ref controls[] = {
        libcocoa_control_button("Show Project Tree", show_panel, app),
        libcocoa_control_button("Update row swatch", patch_panel, app),
    };
    libcocoa_ref stack = libcocoa_stack_create(true, 10, controls, sizeof(controls) / sizeof(*controls));
    libcocoa_window_layout(owner, stack, NULL, 16, 0);
    libcocoa_release(stack);
    for (size_t i = 0; i < sizeof(controls) / sizeof(*controls); ++i) libcocoa_release(controls[i]);
    libcocoa_window_center(owner);
    libcocoa_menu_install_window_list();
    CHECK(wh_window_set_shown(app->parent, true) == WH_OK);
    libcocoa_application_activate();
    show_panel(app);
    if (app->self_test) libcocoa_enqueue_main(self_test, app);
}

static void shutdown(void *opaque)
{
    connection *app = opaque;
    app->quitting = true;
    disconnect_panel(app);
    CHECK(wh_window_destroy(app->panel) == WH_OK);
    CHECK(wh_window_destroy(app->parent) == WH_OK);
    CHECK(wh_context_destroy(app->windows) == WH_OK);
    if (app->self_test_passed) {
        puts("Disabled item, checked item, submenu, focus return, resize, minimize, restore, reopen, child-first close passed");
        puts("Desktop panel self-test passed");
    }
}

int main(int argc, char **argv)
{
    connection app = {.model.details = true};
    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--self-test")) app.self_test = true;
        if (!strcmp(argv[i], "--accesskit")) app.use_accesskit = true;
    }
    libcocoa_application_run(&(libcocoa_application_callbacks){
        .quit_title = "Quit Desktop Platform Connection", .start = start, .quit = quit,
        .shutdown = shutdown, .context = &app,
    });
    return EXIT_SUCCESS;
}
