#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <objbase.h>
#include <math.h>
#include <string.h>

#include <accessibilitybridge/win32.h>
#include <uisurface/win32.h>
#include <windowhost/win32.h>

#include "check.h"
#include "desktop_panel_model.h"

enum { SHOW_PANEL = 100, UPDATE_SWATCH, FOCUS_PARENT = WM_APP + 1 };

typedef struct {
    wh_context *windows;
    wh_window *parent, *panel;
    panel_model model;
    ab_win32 *accessibility;
    bool quitting;
    unsigned closes, panel_closed_at, parent_closed_at;
} connection;

static wh_state state(wh_window *window)
{
    wh_state result;
    CHECK(wh_window_get_state(window, &result) == WH_OK);
    return result;
}

static void disconnect_panel(connection *app)
{
    CHECK(ab_win32_detach(app->accessibility) == AB_OK);
    app->accessibility = NULL;
    panel_model_close(&app->model);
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
            if (!app->quitting) PostMessageW(wh_win32_window(app->parent), FOCUS_PARENT, 0, 0);
        } else {
            app->parent_closed_at = ++app->closes;
            PostQuitMessage(0);
        }
    }
}

static void text(HDC dc, double scale, double x, double y, double width, double height, const char *label)
{
    wchar_t title[128];
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, label, -1, title, sizeof(title) / sizeof(*title)))
        return;
    RECT box = {(LONG)(x * scale), (LONG)(y * scale), (LONG)((x + width) * scale), (LONG)((y + height) * scale)};
    DrawTextW(dc, title, -1, &box, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
}

static void draw_labels(void *opaque, void *context)
{
    const panel_model *model = opaque;
    HDC dc = context;
    const double scale = uisurface_get_metrics(model->surface).scale;
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(24, 38, 55));
    HFONT font = CreateFontW(-(int)(14 * scale), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    const HGDIOBJ previous = font ? SelectObject(dc, font) : NULL;
    text(dc, scale, 16, 12, 350, 30, "Project Tree");
    for (size_t i = 0; i < ab_count(model->tree); ++i) {
        const ab_node *node = ab_node_at(model->tree, i);
        if (node->id == WORKSPACE || node->id == TREE || node->role == AB_MENU || !ab_visible(model->tree, node->id))
            continue;
        const ab_rect box = node->bounds;
        SetTextColor(dc, node->state & AB_DISABLED ? RGB(97, 105, 116) : RGB(24, 38, 55));
        text(dc, scale, box.x + 8, box.y, box.width - 16, box.height, node->name);
        if (node->state & AB_CHECKED)
            text(dc, scale, box.x + box.width - 27, box.y, 21, box.height, "\xE2\x9C\x93");
    }
    if (previous) SelectObject(dc, previous);
    if (font) DeleteObject(font);
}

static LRESULT CALLBACK panel_input(HWND window, UINT message, WPARAM wparam, LPARAM lparam,
                                     UINT_PTR subclass, DWORD_PTR data)
{
    connection *app = (connection *)data;
    if (message == WM_NCDESTROY) RemoveWindowSubclass(window, panel_input, subclass);
    if (!app->model.tree) return DefSubclassProc(window, message, wparam, lparam);
    switch (message) {
    case WM_LBUTTONDOWN: case WM_LBUTTONUP: {
        const double scale = uisurface_get_metrics(app->model.surface).scale;
        SetFocus(window);
        panel_model_pointer(&app->model, message == WM_LBUTTONDOWN,
                            GET_X_LPARAM(lparam) / scale, GET_Y_LPARAM(lparam) / scale);
        return 0;
    }
    case WM_RBUTTONUP: {
        const double scale = uisurface_get_metrics(app->model.surface).scale;
        const ab_id id = ab_hit(app->model.tree, GET_X_LPARAM(lparam) / scale, GET_Y_LPARAM(lparam) / scale);
        if (id == PROJECT || id == SEQUENCE) ab_request(app->model.tree, id, AB_SHOW_MENU);
        return 0;
    }
    case WM_KEYDOWN: {
        if ((lparam & (1L << 30)) || GetKeyState(VK_CONTROL) < 0 || GetKeyState(VK_MENU) < 0) break;
        panel_key key;
        switch (wparam) {
        case VK_TAB: key = PANEL_KEY_TAB; break;
        case VK_SPACE: key = PANEL_KEY_SPACE; break;
        case VK_RETURN: key = PANEL_KEY_ENTER; break;
        case VK_ESCAPE: key = PANEL_KEY_ESCAPE; break;
        case VK_LEFT: key = PANEL_KEY_LEFT; break;
        case VK_RIGHT: key = PANEL_KEY_RIGHT; break;
        case VK_UP: key = PANEL_KEY_UP; break;
        case VK_DOWN: key = PANEL_KEY_DOWN; break;
        default: return DefSubclassProc(window, message, wparam, lparam);
        }
        if (panel_model_key(&app->model, key)) return 0;
        break;
    }
    }
    return DefSubclassProc(window, message, wparam, lparam);
}

static void show_panel(connection *app)
{
    if (app->panel && state(app->panel).closed) {
        CHECK(wh_window_destroy(app->panel) == WH_OK);
        app->panel = NULL;
    }
    if (!app->panel) {
        const wh_window_options options = {"Floating Project Tree", 420, 296, app->parent, window_event, app};
        CHECK(wh_window_create(app->windows, &options, &app->panel) == WH_OK);
        HWND panel = wh_win32_window(app->panel);
        panel_model_open(&app->model, NULL, NULL);
        const uisurface_win32_options surface_options = {
            .background_rgb = 0xeef2f6, .redraw = panel_model_geometry,
            .context = &app->model, .draw_overlay = draw_labels};
        CHECK(uisurface_win32_attach(app->model.surface, panel, &surface_options) == UISURFACE_OK);
        app->accessibility = ab_win32_attach(app->model.tree, panel);
        CHECK(app->accessibility);
        CHECK(SetWindowSubclass(panel, panel_input, 1, (DWORD_PTR)app));
    }
    CHECK(wh_window_set_shown(app->panel, true) == WH_OK);
    CHECK(wh_window_request_focus(app->panel) == WH_OK);
}

static LRESULT CALLBACK parent_input(HWND window, UINT message, WPARAM wparam, LPARAM lparam,
                                      UINT_PTR subclass, DWORD_PTR data)
{
    connection *app = (connection *)data;
    if (message == WM_NCDESTROY) RemoveWindowSubclass(window, parent_input, subclass);
    if (message == FOCUS_PARENT && !app->quitting) {
        CHECK(wh_window_request_focus(app->parent) == WH_OK);
        return 0;
    }
    if (message == WM_COMMAND && HIWORD(wparam) == BN_CLICKED) {
        if (LOWORD(wparam) == SHOW_PANEL) show_panel(app);
        if (LOWORD(wparam) == UPDATE_SWATCH) panel_model_patch(&app->model);
        return 0;
    }
    return DefSubclassProc(window, message, wparam, lparam);
}

static void button(HWND parent, int id, int y, const wchar_t *title)
{
    const UINT dpi = GetDpiForWindow(parent);
    HINSTANCE module = GetModuleHandleW(NULL);
    CHECK(CreateWindowW(L"BUTTON", title, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        MulDiv(16, dpi, 96), MulDiv(y, dpi, 96), MulDiv(220, dpi, 96), MulDiv(34, dpi, 96),
        parent, (HMENU)(INT_PTR)id, module, NULL));
}

static void setup(connection *app)
{
    CHECK(wh_win32_initialize() == WH_OK);
    CHECK(wh_context_create(&app->windows) == WH_OK);
    const wh_window_options options = {"Desktop Platform Connection", 412, 220, NULL, window_event, app};
    CHECK(wh_window_create(app->windows, &options, &app->parent) == WH_OK);
    const HWND owner = wh_win32_window(app->parent);
    CHECK(SetWindowSubclass(owner, parent_input, 1, (DWORD_PTR)app));
    button(owner, SHOW_PANEL, 16, L"Show Project Tree");
    button(owner, UPDATE_SWATCH, 60, L"Update row swatch");
    CHECK(wh_window_set_shown(app->parent, true) == WH_OK);
    show_panel(app);
}

static void flush_messages(void)
{
    MSG message;
    while (PeekMessageW(&message, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

static uisurface_metrics check_panel_geometry(const connection *app, HWND panel)
{
    const UINT dpi = GetDpiForWindow(panel);
    RECT client;
    CHECK(dpi && GetClientRect(panel, &client));
    wh_metrics host;
    CHECK(wh_window_get_metrics(app->panel, &host) == WH_OK);
    const uisurface_metrics surface = uisurface_get_metrics(app->model.surface);
    CHECK(host.scale == dpi / 96.0 && surface.scale == host.scale);
    CHECK(host.pixel_width == (uint32_t)(client.right - client.left));
    CHECK(host.pixel_height == (uint32_t)(client.bottom - client.top));
    CHECK(surface.pixel_width == host.pixel_width && surface.pixel_height == host.pixel_height);
    return surface;
}

static void self_test(connection *app)
{
    const HWND panel = wh_win32_window(app->panel), parent = wh_win32_window(app->parent);
    CHECK(GetWindow(panel, GW_OWNER) == parent);
    const uisurface_metrics metrics = check_panel_geometry(app, panel);
    const uisurface_rect patch = panel_swatch_rect;
    const RECT expected = {
        (LONG)floor(patch.x * metrics.scale), (LONG)floor(patch.y * metrics.scale),
        (LONG)ceil((patch.x + patch.width) * metrics.scale), (LONG)ceil((patch.y + patch.height) * metrics.scale)
    };
    UpdateWindow(panel);
    panel_model_patch(&app->model);
    RECT dirty;
    CHECK(GetUpdateRect(panel, &dirty, FALSE) && EqualRect(&dirty, &expected));
    UpdateWindow(panel);
    CHECK(!GetUpdateRect(panel, &dirty, FALSE));

    ab_bridge *tree = app->model.tree;
    CHECK(ab_request(tree, PROJECT, AB_SHOW_MENU) == AB_OK);
    CHECK(ab_visible(tree, UNAVAILABLE) && ab_request(tree, UNAVAILABLE, AB_PRESS) == AB_REJECTED);
    CHECK(ab_find(tree, DETAILS)->state & AB_CHECKED);
    CHECK(ab_request(tree, DETAILS, AB_PRESS) == AB_OK);
    CHECK(ab_request(tree, OPEN_MENU, AB_PRESS) == AB_OK && !(ab_find(tree, DETAILS)->state & AB_CHECKED));
    CHECK(ab_request(tree, SORT, AB_PRESS) == AB_OK && ab_focus(tree) == BY_NAME);
    CHECK(panel_model_key(&app->model, PANEL_KEY_ESCAPE) && ab_focus(tree) == SORT);
    CHECK(panel_model_key(&app->model, PANEL_KEY_ESCAPE) && ab_focus(tree) == PROJECT);

    CHECK(wh_window_set_content_size(app->panel, metrics.width + 24, metrics.height + 8) == WH_OK);
    const uisurface_metrics resized = check_panel_geometry(app, panel);
    CHECK(resized.generation > metrics.generation && resized.pixel_width > metrics.pixel_width &&
          resized.pixel_height > metrics.pixel_height);
    ShowWindow(parent, SW_MINIMIZE);
    CHECK(state(app->parent).minimized && !state(app->panel).shown && !IsWindowVisible(panel));
    ShowWindow(parent, SW_RESTORE);
    CHECK(!state(app->parent).minimized && state(app->panel).shown && IsWindowVisible(panel));

    CHECK(wh_window_request_close(app->panel, NULL) == WH_OK);
    CHECK(state(app->panel).closed && !app->model.tree);
    flush_messages();
    CHECK(state(app->parent).focused);
    show_panel(app);
    CHECK(state(app->panel).shown && ab_focus(app->model.tree) == PROJECT);
    CHECK(wh_window_request_close(app->parent, NULL) == WH_OK);
    CHECK(state(app->parent).closed && state(app->panel).closed && app->panel_closed_at < app->parent_closed_at);
    printf("Scale %.2f: %ld x %ld px patch, %u x %u to %u x %u px backing, menu state and owned window passed\n",
           metrics.scale, (long)(expected.right - expected.left), (long)(expected.bottom - expected.top),
           metrics.pixel_width, metrics.pixel_height, resized.pixel_width, resized.pixel_height);
}

int main(int argc, char **argv)
{
    CHECK(SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2));
    CHECK(SUCCEEDED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED)));
    connection app = {.model.details = true};
    setup(&app);
    if (argc == 2 && !strcmp(argv[1], "--self-test")) self_test(&app);
    MSG message;
    int result;
    while ((result = GetMessageW(&message, NULL, 0, 0)) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    CHECK(result == 0);
    CHECK(wh_window_destroy(app.panel) == WH_OK);
    CHECK(wh_window_destroy(app.parent) == WH_OK);
    CHECK(wh_context_destroy(app.windows) == WH_OK);
    CoUninitialize();
    return (int)message.wParam;
}
