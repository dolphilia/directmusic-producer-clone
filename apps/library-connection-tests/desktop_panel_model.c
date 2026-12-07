#include "desktop_panel_model.h"
#include "check.h"

const uisurface_rect panel_swatch_rect = {344, 61, 32, 16};

static void fill_tile(uint8_t *data, size_t stride, uisurface_pixels tile, uisurface_pixels rect,
                      uint32_t rgb)
{
    const uint32_t left = rect.x > tile.x ? rect.x : tile.x;
    const uint32_t top = rect.y > tile.y ? rect.y : tile.y;
    const uint32_t right = rect.x + rect.width < tile.x + tile.width ? rect.x + rect.width : tile.x + tile.width;
    const uint32_t bottom = rect.y + rect.height < tile.y + tile.height ? rect.y + rect.height : tile.y + tile.height;
    if (left >= right || top >= bottom) return;
    for (uint32_t y = top; y < bottom; ++y) {
        uint8_t *pixel = data + (y - tile.y) * stride + (left - tile.x) * 4;
        for (uint32_t x = left; x < right; ++x, pixel += 4) {
            pixel[0] = (uint8_t)(rgb >> 16);
            pixel[1] = (uint8_t)(rgb >> 8);
            pixel[2] = (uint8_t)rgb;
            pixel[3] = 255;
        }
    }
}

static uint32_t node_color(const panel_model *app, const ab_node *node)
{
    if (node->role == AB_MENU || node->role == AB_TREE) return 0xd8e1ed;
    if (node->id == app->focused) return 0xb6d1fa;
    if (node->state & AB_SELECTED) return 0xd0e3fa;
    return node->state & AB_DISABLED ? 0xe8ebef : 0xfbfcfe;
}

static void paint(panel_model *app, const uisurface_rect *dirty)
{
    const uisurface_metrics m = uisurface_get_metrics(app->surface);
    uisurface_pixels tile = {0, 0, m.pixel_width, m.pixel_height};
    if (dirty) CHECK(uisurface_project(app->surface, *dirty, &tile) == UISURFACE_OK);
    if (!tile.width || !tile.height) return;

    const size_t stride = (size_t)tile.width * 4;
    uint8_t *data = malloc(stride * tile.height);
    CHECK(data);
    fill_tile(data, stride, tile, tile, 0xeef2f6);
    for (size_t i = 0; i < ab_count(app->tree); ++i) {
        const ab_node *node = ab_node_at(app->tree, i);
        if (node->id == WORKSPACE || !ab_visible(app->tree, node->id)) continue;
        const ab_rect b = node->bounds;
        uisurface_pixels rect;
        CHECK(uisurface_project(app->surface, (uisurface_rect){b.x, b.y, b.width, b.height}, &rect) == UISURFACE_OK);
        fill_tile(data, stride, tile, rect, node_color(app, node));
    }
    uisurface_pixels patch;
    CHECK(uisurface_project(app->surface, panel_swatch_rect, &patch) == UISURFACE_OK);
    fill_tile(data, stride, tile, patch, app->alternate_swatch ? 0xdd6937 : 0x276995);
    CHECK(uisurface_update(app->surface, m.generation, dirty, data, stride, stride * tile.height) == UISURFACE_OK);
    free(data);
}

static void publish(panel_model *app)
{
    const ab_node nodes[] = {
        {WORKSPACE, 0, "Project workspace", AB_GROUP, {0, 0, app->width, app->height}, 0, 0},
        {TREE, WORKSPACE, "Project Tree", AB_TREE, {16, 48, 384, 78}, 0, 0},
        {PROJECT, TREE, "Demo Project", AB_TREE_ROW, {22, 54, 372, 30},
            (app->expanded ? AB_EXPANDED : 0) | (app->selected == PROJECT ? AB_SELECTED : 0),
            AB_SELECT | AB_FOCUS | AB_EXPAND | AB_COLLAPSE | AB_SHOW_MENU},
        {SEQUENCE, PROJECT, "Sequence", AB_TREE_ROW, {42, 89, 352, 28},
            (app->expanded ? 0 : AB_HIDDEN) | (app->selected == SEQUENCE ? AB_SELECTED : 0),
            AB_SELECT | AB_FOCUS | AB_SHOW_MENU},
        {OPEN_MENU, WORKSPACE, "Open Row Menu", AB_BUTTON, {16, 136, 152, 29}, 0, AB_PRESS | AB_FOCUS},
        {MENU, WORKSPACE, "Row actions", AB_MENU, {16, 173, 204, 106},
            app->menu_open ? AB_EXPANDED : AB_HIDDEN, 0},
        {UNAVAILABLE, MENU, "Delete unavailable", AB_MENU_ITEM, {22, 178, 192, 28}, AB_DISABLED, AB_PRESS},
        {DETAILS, MENU, "Include details", AB_MENU_ITEM, {22, 211, 192, 28},
            AB_CHECKABLE | (app->details ? AB_CHECKED : 0), AB_PRESS | AB_FOCUS},
        {SORT, MENU, "Sort options", AB_MENU_ITEM, {22, 245, 192, 28},
            app->submenu_open ? AB_EXPANDED : 0, AB_PRESS | AB_FOCUS | AB_SHOW_MENU | AB_EXPAND | AB_COLLAPSE},
        {SORT_MENU, SORT, "Sort", AB_MENU, {227, 238, 150, 41}, app->submenu_open ? AB_EXPANDED : AB_HIDDEN, 0},
        {BY_NAME, SORT_MENU, "By name", AB_MENU_ITEM, {233, 245, 138, 28}, 0, AB_PRESS | AB_FOCUS},
    };
    CHECK(ab_replace(app->tree, nodes, sizeof(nodes) / sizeof(*nodes), WORKSPACE, app->focused) == AB_OK);
    paint(app, NULL);
    if (app->repaint_labels) app->repaint_labels(app->host);
}

static void set_submenu_open(panel_model *app, bool open)
{
    app->submenu_open = open;
    app->focused = open ? BY_NAME : SORT;
}

static void dismiss_menu(panel_model *app)
{
    if (app->submenu_open) {
        set_submenu_open(app, false);
    } else {
        app->menu_open = false;
        app->focused = app->menu_origin;
    }
}

static bool command(void *opaque, ab_id id, ab_action action)
{
    panel_model *app = opaque;
    switch (action) {
        case AB_SELECT: app->selected = id; app->focused = id; break;
        case AB_FOCUS: app->focused = id; break;
        case AB_EXPAND: case AB_COLLAPSE:
            if (id == SORT) {
                set_submenu_open(app, action == AB_EXPAND);
                break;
            }
            app->expanded = action == AB_EXPAND;
            if (!app->expanded) app->selected = app->focused = PROJECT;
            break;
        case AB_SHOW_MENU: case AB_PRESS:
            if (id == SORT) {
                set_submenu_open(app, true);
            } else if (id == DETAILS || id == BY_NAME) {
                if (id == DETAILS) app->details = !app->details;
                app->submenu_open = false;
                dismiss_menu(app);
            } else {
                app->menu_origin = id == OPEN_MENU ? app->selected : id;
                app->menu_open = true;
                app->submenu_open = false;
                app->focused = DETAILS;
            }
            break;
    }
    publish(app);
    return true;
}

void panel_model_geometry(void *opaque, uisurface *surface, uisurface_result result)
{
    panel_model *app = opaque;
    CHECK(result == UISURFACE_OK);
    const uisurface_metrics m = uisurface_get_metrics(surface);
    app->width = m.width;
    app->height = m.height;
    publish(app);
}

static bool activate_node(panel_model *app, ab_id id)
{
    const ab_node *node = ab_find(app->tree, id);
    if (!node) return false;
    const ab_action action = node->actions & AB_PRESS ? AB_PRESS : AB_SHOW_MENU;
    return ab_request(app->tree, id, action) == AB_OK;
}

void panel_model_pointer(panel_model *app, bool down, double x, double y)
{
    if (down) {
        app->pressed = ab_hit(app->tree, x, y);
        return;
    }
    const ab_id hit = ab_hit(app->tree, x, y);
    if (hit && hit == app->pressed) {
        if (hit == PROJECT || hit == SEQUENCE) (void)ab_request(app->tree, hit, AB_SELECT);
        else (void)activate_node(app, hit);
    }
    app->pressed = 0;
}

bool panel_model_key(panel_model *app, panel_key key_code)
{
    if (key_code == PANEL_KEY_ESCAPE && app->menu_open) {
        dismiss_menu(app);
        publish(app);
        return true;
    }
    if (key_code == PANEL_KEY_ENTER || key_code == PANEL_KEY_SPACE)
        return activate_node(app, app->focused);
    if (app->menu_open) {
        if (key_code == PANEL_KEY_RIGHT && app->focused == SORT) return activate_node(app, SORT);
        if (key_code == PANEL_KEY_TAB || key_code == PANEL_KEY_UP || key_code == PANEL_KEY_DOWN) {
            const ab_id focus = app->submenu_open ? BY_NAME : (app->focused == DETAILS ? SORT : DETAILS);
            return ab_request(app->tree, focus, AB_FOCUS) == AB_OK;
        }
        return false;
    }
    if (key_code == PANEL_KEY_TAB) {
        const ab_id focus = app->focused == OPEN_MENU ? app->selected : OPEN_MENU;
        return ab_request(app->tree, focus, AB_FOCUS) == AB_OK;
    }
    if (key_code == PANEL_KEY_UP) return ab_request(app->tree, PROJECT, AB_SELECT) == AB_OK;
    if (key_code == PANEL_KEY_DOWN) return ab_request(app->tree, SEQUENCE, AB_SELECT) == AB_OK;
    if (key_code == PANEL_KEY_RIGHT) return ab_request(app->tree, PROJECT, AB_EXPAND) == AB_OK;
    if (key_code == PANEL_KEY_LEFT) return ab_request(app->tree, PROJECT, AB_COLLAPSE) == AB_OK;
    return false;
}

void panel_model_patch(panel_model *app)
{
    if (!app->surface || app->menu_open) return;
    app->alternate_swatch = !app->alternate_swatch;
    paint(app, &panel_swatch_rect);
}

void panel_model_open(panel_model *app, void (*repaint_labels)(void *), void *host)
{
    app->focused = app->selected = PROJECT;
    app->pressed = 0;
    app->menu_open = app->submenu_open = false;
    app->expanded = true;
    app->tree = ab_create(command, app);
    app->surface = uisurface_create();
    CHECK(app->tree && app->surface);
    app->repaint_labels = repaint_labels;
    app->host = host;
}

void panel_model_close(panel_model *app)
{
    uisurface_destroy(app->surface);
    app->surface = NULL;
    CHECK(ab_destroy(app->tree) == AB_OK);
    app->tree = NULL;
}
