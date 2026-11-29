#define WINVER 0x0410
#define _WIN32_WINDOWS 0x0410
#define _WIN32_IE 0x0500
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <commctrl.h>
#include "resource.h"
#include "workspace.h"

enum { BAR_WIDTH = 152, BAR_HEIGHT = 28, TREE_WIDTH = 154, TREE_HEIGHT = 186,
       TREE_HEADER = 18, STATUS_HEIGHT = 20, DOCK_MARGIN = 5 };
enum Dock { DOCK_TOP, DOCK_BOTTOM, DOCK_LEFT, DOCK_RIGHT, DOCK_FLOAT };

typedef struct {
    HWND body, control, floating;
    const char *title;
    BOOL isTree, visible;
    enum Dock dock;
    int offset;
} Pane;

typedef struct {
    HWND window, content, status;
    BOOL showStatus;
    Pane bar, tree;
    Pane *dragging;
    POINT dragStart, dragOffset;
    RECT outline;
    BOOL showingOutline;
} Workspace;

static Workspace workspace;
static const char frameClass[] = "ReferenceDockWorkspace";
static const char paneClass[] = "ReferenceDockPane";
static const char floatClass[] = "ReferenceFloatingPane";

static void report(const char *message)
{
    SendMessageA(workspace.status, SB_SETTEXTA, 0, (LPARAM)message);
}

static RECT toolbar_row(RECT area, enum Dock dock)
{
    RECT row = {area.left, area.top, area.right, area.top + BAR_HEIGHT};
    if (dock == DOCK_BOTTOM)
        OffsetRect(&row, 0, area.bottom - row.bottom);
    return row;
}

static RECT dock_box(const Pane *pane, RECT area, enum Dock dock, int offset)
{
    if (!pane->isTree) {
        RECT row = toolbar_row(area, dock);
        int maxOffset = row.right - BAR_WIDTH;
        if (offset > maxOffset)
            offset = maxOffset;
        if (offset < 0)
            offset = 0;
        row.left += offset;
        row.right = row.left + BAR_WIDTH;
        return row;
    }
    area.top += BAR_HEIGHT;
    area.bottom -= BAR_HEIGHT;
    if (dock == DOCK_LEFT)
        area.right = area.left + TREE_WIDTH;
    else
        area.left = area.right - TREE_WIDTH;
    return area;
}

static RECT work_area(void)
{
    RECT area;
    GetClientRect(workspace.window, &area);
    if (workspace.showStatus)
        area.bottom -= STATUS_HEIGHT;
    return area;
}

static void refresh_checks(void)
{
    HMENU menu = GetMenu(workspace.window);
    CheckMenuItem(menu, ID_SHOW_TOOLBAR, MF_BYCOMMAND |
                  (workspace.bar.visible ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(menu, ID_SHOW_TREE, MF_BYCOMMAND |
                  (workspace.tree.visible ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(menu, ID_SHOW_STATUS, MF_BYCOMMAND |
                  (workspace.showStatus ? MF_CHECKED : MF_UNCHECKED));
}

static void layout_workspace(void)
{
    RECT area = work_area();
    Pane *panes[] = {&workspace.bar, &workspace.tree};
    for (int i = 0; i < 2; ++i) {
        Pane *pane = panes[i];
        if (!pane->visible || pane->dock == DOCK_FLOAT)
            continue;
        RECT box = dock_box(pane, area, pane->dock, pane->offset);
        MoveWindow(pane->body, box.left, box.top, box.right - box.left, box.bottom - box.top, TRUE);
    }

    RECT editor = area;
    editor.top += BAR_HEIGHT + DOCK_MARGIN;
    editor.bottom -= BAR_HEIGHT + DOCK_MARGIN;
    editor.left += DOCK_MARGIN;
    editor.right -= DOCK_MARGIN;
    if (workspace.tree.visible && workspace.tree.dock == DOCK_LEFT)
        editor.left += TREE_WIDTH;
    if (workspace.tree.visible && workspace.tree.dock == DOCK_RIGHT)
        editor.right -= TREE_WIDTH;
    MoveWindow(workspace.content, editor.left, editor.top, editor.right - editor.left,
               editor.bottom - editor.top, TRUE);
    SendMessageA(workspace.status, WM_SIZE, 0, 0);
    InvalidateRect(workspace.window, NULL, TRUE);
}

static void show_pane(Pane *pane, BOOL visible)
{
    pane->visible = visible;
    if (pane->dock == DOCK_FLOAT)
        ShowWindow(pane->floating, visible ? SW_SHOWNOACTIVATE : SW_HIDE);
    else
        ShowWindow(pane->body, visible ? SW_SHOW : SW_HIDE);
    refresh_checks();
    layout_workspace();
}

static void move_to_dock(Pane *pane, enum Dock dock, int offset)
{
    if (pane->dock == DOCK_FLOAT) {
        SetParent(pane->body, workspace.window);
        ShowWindow(pane->floating, SW_HIDE);
    }
    pane->dock = dock;
    pane->offset = offset;
    show_pane(pane, TRUE);
    report(pane->isTree ? (dock == DOCK_LEFT ? "Tree docked left." : "Tree docked right.")
                        : (dock == DOCK_TOP ? "Toolbar docked at the top." : "Toolbar docked at the bottom."));
}

static void move_to_float(Pane *pane, RECT box)
{
    pane->dock = DOCK_FLOAT;
    SetParent(pane->body, pane->floating);
    SetWindowPos(pane->floating, HWND_TOP, box.left, box.top, box.right - box.left,
                 box.bottom - box.top, SWP_NOACTIVATE);
    RECT area;
    GetClientRect(pane->floating, &area);
    MoveWindow(pane->body, 0, 0, area.right, area.bottom, TRUE);
    ShowWindow(pane->body, SW_SHOW);
    show_pane(pane, TRUE);
    report(pane->isTree ? "Tree floating." : "Toolbar floating.");
}

static void invert_outline(RECT box)
{
    HDC dc = GetDC(NULL);
    if (dc) {
        DrawFocusRect(dc, &box);
        ReleaseDC(NULL, dc);
    }
}

static void erase_outline(void)
{
    if (workspace.showingOutline) {
        invert_outline(workspace.outline);
        workspace.showingOutline = FALSE;
    }
}

static void cancel_drag(void)
{
    if (!workspace.dragging)
        return;
    erase_outline();
    workspace.dragging = NULL;
    if (GetCapture() == workspace.window)
        ReleaseCapture();
}

static void start_drag(Pane *pane, HWND source)
{
    if (workspace.dragging)
        return;

    RECT box;
    GetWindowRect(source, &box);
    GetCursorPos(&workspace.dragStart);
    workspace.dragOffset.x = workspace.dragStart.x - box.left;
    workspace.dragOffset.y = workspace.dragStart.y - box.top;
    workspace.dragging = pane;
    SetFocus(workspace.window);
    SetCapture(workspace.window);
}

static RECT floating_box(const Pane *pane, POINT screen)
{
    RECT box = {0, 0, pane->isTree ? TREE_WIDTH : BAR_WIDTH,
                      pane->isTree ? TREE_HEIGHT : BAR_HEIGHT};
    AdjustWindowRectEx(&box, WS_CAPTION | WS_SYSMENU | WS_POPUP, FALSE, WS_EX_TOOLWINDOW);
    int width = box.right - box.left;
    int height = box.bottom - box.top;
    int gripX = min(workspace.dragOffset.x, width - 12);
    int gripY = min(workspace.dragOffset.y, height - 12);
    SetRect(&box, screen.x - gripX, screen.y - gripY, screen.x - gripX + width,
            screen.y - gripY + height);

    RECT desktop;
    if (SystemParametersInfoA(SPI_GETWORKAREA, 0, &desktop, 0)) {
        if (box.right > desktop.right)
            OffsetRect(&box, desktop.right - box.right, 0);
        if (box.bottom > desktop.bottom)
            OffsetRect(&box, 0, desktop.bottom - box.bottom);
        if (box.left < desktop.left)
            OffsetRect(&box, desktop.left - box.left, 0);
        if (box.top < desktop.top)
            OffsetRect(&box, 0, desktop.top - box.top);
    }
    return box;
}

static enum Dock drop_target(const Pane *pane, POINT screen, RECT *box, int *offset)
{
    POINT local = screen;
    ScreenToClient(workspace.window, &local);
    RECT area = work_area();
    enum Dock dock = DOCK_FLOAT;
    if (PtInRect(&area, local)) {
        if (pane->isTree && local.y >= BAR_HEIGHT && local.y < area.bottom - BAR_HEIGHT) {
            if (local.x < 76)
                dock = DOCK_LEFT;
            else if (local.x >= area.right - 76)
                dock = DOCK_RIGHT;
        } else if (!pane->isTree) {
            if (local.y < BAR_HEIGHT)
                dock = DOCK_TOP;
            else if (local.y >= area.bottom - BAR_HEIGHT)
                dock = DOCK_BOTTOM;
        }
    }

    if (dock == DOCK_FLOAT) {
        *box = floating_box(pane, screen);
    } else {
        *offset = local.x - workspace.dragOffset.x;
        *box = dock_box(pane, area, dock, *offset);
        MapWindowPoints(workspace.window, NULL, (POINT *)box, 2);
    }
    return dock;
}

static void update_drag(BOOL commit)
{
    Pane *pane = workspace.dragging;
    if (!pane)
        return;
    POINT point;
    GetCursorPos(&point);
    if (!workspace.showingOutline &&
        point.x > workspace.dragStart.x - GetSystemMetrics(SM_CXDRAG) &&
        point.x < workspace.dragStart.x + GetSystemMetrics(SM_CXDRAG) &&
        point.y > workspace.dragStart.y - GetSystemMetrics(SM_CYDRAG) &&
        point.y < workspace.dragStart.y + GetSystemMetrics(SM_CYDRAG)) {
        if (commit)
            cancel_drag();
        return;
    }

    RECT box;
    int offset = 0;
    enum Dock dock = drop_target(pane, point, &box, &offset);
    if (commit) {
        cancel_drag();
        if (dock == DOCK_FLOAT)
            move_to_float(pane, box);
        else
            move_to_dock(pane, dock, offset);
    } else if (!workspace.showingOutline || !EqualRect(&workspace.outline, &box)) {
        erase_outline();
        workspace.outline = box;
        invert_outline(box);
        workspace.showingOutline = TRUE;
    }
}

static HTREEITEM add_tree_item(HWND tree, HTREEITEM parent, char *text)
{
    TVINSERTSTRUCTA item = {0};
    item.hParent = parent;
    item.hInsertAfter = TVI_LAST;
    item.item.mask = TVIF_TEXT;
    item.item.pszText = text;
    return (HTREEITEM)SendMessageA(tree, TVM_INSERTITEMA, 0, (LPARAM)&item);
}

static HWND create_pane_control(Pane *pane, HWND body, HINSTANCE instance)
{
    if (pane->isTree) {
        HWND tree = CreateWindowExA(WS_EX_CLIENTEDGE, WC_TREEVIEWA, "",
                                    WS_CHILD | WS_VISIBLE | TVS_HASBUTTONS | TVS_HASLINES |
                                    TVS_LINESATROOT | TVS_SHOWSELALWAYS,
                                    0, 0, 0, 0, body, NULL, instance, NULL);
        if (!tree)
            return NULL;
        HTREEITEM root = add_tree_item(tree, TVI_ROOT, "Library");
        HTREEITEM folder = add_tree_item(tree, root, "Collections");
        add_tree_item(tree, folder, "Sample items");
        add_tree_item(tree, root, "Documents");
        TreeView_Expand(tree, root, TVE_EXPAND);
        TreeView_SelectItem(tree, folder);
        return tree;
    }

    HWND bar = CreateWindowExA(0, TOOLBARCLASSNAMEA, "",
                               WS_CHILD | WS_VISIBLE | TBSTYLE_FLAT | CCS_NORESIZE |
                               CCS_NOPARENTALIGN | CCS_NODIVIDER, 0, 0, 0, 0, body, NULL, instance, NULL);
    if (!bar)
        return NULL;
    SendMessageA(bar, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);
    LRESULT base = SendMessageA(bar, TB_LOADIMAGES, IDB_STD_SMALL_COLOR, (LPARAM)HINST_COMMCTRL);
    TBBUTTON buttons[] = {
        {(int)(base + STD_FILENEW), ID_DOCK_TOOL_BUTTON, TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
        {(int)(base + STD_FIND), ID_DOCK_TOOL_CHECK, TBSTATE_ENABLED,
         TBSTYLE_CHECK, {0}, 0, 0},
        {(int)(base + STD_FILESAVE), ID_DISABLED_SAMPLE, 0, TBSTYLE_BUTTON, {0}, 0, 0}
    };
    SendMessageA(bar, TB_ADDBUTTONSA, 3, (LPARAM)buttons);
    return bar;
}

static LRESULT CALLBACK pane_proc(HWND window, UINT message, WPARAM wp, LPARAM lp)
{
    Pane *pane = (Pane *)GetWindowLongA(window, GWL_USERDATA);
    switch (message) {
    case WM_NCCREATE:
        SetWindowLongA(window, GWL_USERDATA, (LONG)((CREATESTRUCTA *)lp)->lpCreateParams);
        break;
    case WM_CREATE:
        pane->control = create_pane_control(pane, window, ((CREATESTRUCTA *)lp)->hInstance);
        return pane->control ? 0 : -1;
    case WM_SIZE: {
        int width = LOWORD(lp), height = HIWORD(lp);
        if (pane->isTree)
            MoveWindow(pane->control, 2, TREE_HEADER, width - 4, height - TREE_HEADER - 2, TRUE);
        else
            MoveWindow(pane->control, 15, 2, width - 17, height - 4, TRUE);
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT paint;
        RECT area;
        BeginPaint(window, &paint);
        GetClientRect(window, &area);
        DrawEdge(paint.hdc, &area, EDGE_RAISED, BF_RECT | BF_ADJUST);
        if (pane->isTree) {
            area.bottom = TREE_HEADER - 1;
            area.left += 5;
            SelectObject(paint.hdc, GetStockObject(DEFAULT_GUI_FONT));
            SetBkMode(paint.hdc, TRANSPARENT);
            DrawTextA(paint.hdc, "Library", -1, &area, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        } else {
            RECT grip = {4, 5, 7, BAR_HEIGHT - 5};
            DrawEdge(paint.hdc, &grip, BDR_RAISEDINNER, BF_RECT);
            OffsetRect(&grip, 4, 0);
            DrawEdge(paint.hdc, &grip, BDR_RAISEDINNER, BF_RECT);
        }
        EndPaint(window, &paint);
        return 0;
    }
    case WM_LBUTTONDOWN:
        start_drag(pane, window);
        return 0;
    case WM_COMMAND:
        if (LOWORD(wp) == ID_DOCK_TOOL_BUTTON)
            report("Toolbar button pressed.");
        if (LOWORD(wp) == ID_DOCK_TOOL_CHECK)
            report(SendMessageA(pane->control, TB_ISBUTTONCHECKED, ID_DOCK_TOOL_CHECK, 0) ?
                   "Toolbar option checked." : "Toolbar option cleared.");
        return 0;
    }
    return DefWindowProcA(window, message, wp, lp);
}

static LRESULT CALLBACK floating_proc(HWND window, UINT message, WPARAM wp, LPARAM lp)
{
    Pane *pane = (Pane *)GetWindowLongA(window, GWL_USERDATA);
    switch (message) {
    case WM_NCCREATE:
        SetWindowLongA(window, GWL_USERDATA, (LONG)((CREATESTRUCTA *)lp)->lpCreateParams);
        break;
    case WM_NCLBUTTONDOWN:
        if (wp == HTCAPTION) {
            start_drag(pane, window);
            return 0;
        }
        break;
    case WM_CLOSE:
        cancel_drag();
        show_pane(pane, FALSE);
        return 0;
    }
    return DefWindowProcA(window, message, wp, lp);
}

static BOOL create_pane(Pane *pane, HINSTANCE instance)
{
    pane->floating = CreateWindowExA(WS_EX_TOOLWINDOW, floatClass, pane->title, WS_POPUP |
                                     WS_CAPTION | WS_SYSMENU, 0, 0, 0, 0, workspace.window,
                                     NULL, instance, pane);
    pane->body = CreateWindowExA(0, paneClass, "", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
                                0, 0, 0, 0, workspace.window, NULL, instance, pane);
    return pane->body != NULL && pane->floating != NULL;
}

static LRESULT CALLBACK frame_proc(HWND window, UINT message, WPARAM wp, LPARAM lp)
{
    switch (message) {
    case WM_CREATE: {
        HINSTANCE instance = ((CREATESTRUCTA *)lp)->hInstance;
        workspace.window = window;
        workspace.showStatus = TRUE;
        workspace.bar = (Pane){.title="Tools", .visible=TRUE, .dock=DOCK_TOP};
        workspace.tree = (Pane){.title="Library", .isTree=TRUE, .visible=TRUE, .dock=DOCK_LEFT};
        workspace.content = CreateWindowExA(WS_EX_CLIENTEDGE, "STATIC",
            "Move Tools between the top and bottom rows.\r\nMove Library between the left and right edges.\r\nDrop in the work area to float. Drag the title to dock again.",
            WS_CHILD | WS_VISIBLE | SS_CENTER, 0, 0, 0, 0, window, NULL, instance, NULL);
        workspace.status = CreateWindowExA(0, STATUSCLASSNAMEA, "",
                                          WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, window, NULL, instance, NULL);
        if (!workspace.content || !workspace.status ||
            !create_pane(&workspace.bar, instance) || !create_pane(&workspace.tree, instance))
            return -1;
        SendMessageA(workspace.content, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), FALSE);
        refresh_checks();
        layout_workspace();
        report("Use the toolbar grip or the Library header.");
        return 0;
    }
    case WM_GETMINMAXINFO: {
        MINMAXINFO *info = (MINMAXINFO *)lp;
        info->ptMinTrackSize.x = 430;
        info->ptMinTrackSize.y = 270;
        return 0;
    }
    case WM_SIZE:
        if (workspace.content)
            layout_workspace();
        return 0;
    case WM_MOUSEMOVE:
        update_drag(FALSE);
        break;
    case WM_LBUTTONUP:
        update_drag(TRUE);
        break;
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE && workspace.dragging) {
            cancel_drag();
            report("Drag cancelled.");
            return 0;
        }
        break;
    case WM_CAPTURECHANGED:
    case WM_CANCELMODE:
        cancel_drag();
        break;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_SHOW_TOOLBAR: show_pane(&workspace.bar, !workspace.bar.visible); return 0;
        case ID_SHOW_TREE: show_pane(&workspace.tree, !workspace.tree.visible); return 0;
        case ID_SHOW_STATUS:
            workspace.showStatus = !workspace.showStatus;
            ShowWindow(workspace.status, workspace.showStatus ? SW_SHOW : SW_HIDE);
            refresh_checks();
            layout_workspace();
            return 0;
        case ID_TOOLBAR_TOP: move_to_dock(&workspace.bar, DOCK_TOP, 0); return 0;
        case ID_TOOLBAR_BOTTOM: move_to_dock(&workspace.bar, DOCK_BOTTOM, 0); return 0;
        case ID_TREE_LEFT: move_to_dock(&workspace.tree, DOCK_LEFT, 0); return 0;
        case ID_TREE_RIGHT: move_to_dock(&workspace.tree, DOCK_RIGHT, 0); return 0;
        case ID_CLOSE_WORKSPACE: DestroyWindow(window); return 0;
        }
        break;
    case WM_DESTROY:
        cancel_drag();
        workspace.window = NULL;
        workspace.content = NULL;
        break;
    }
    return DefWindowProcA(window, message, wp, lp);
}

void open_dock_workspace(HWND owner, HINSTANCE instance)
{
    if (workspace.window) {
        ShowWindow(workspace.window, SW_RESTORE);
        SetForegroundWindow(workspace.window);
        return;
    }

    static BOOL registered;
    if (!registered) {
        WNDCLASSA window = {0};
        window.hInstance = instance;
        window.hCursor = LoadCursorA(NULL, IDC_ARROW);
        window.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        window.lpszClassName = paneClass;
        window.lpfnWndProc = pane_proc;
        RegisterClassA(&window);
        window.lpszClassName = floatClass;
        window.lpfnWndProc = floating_proc;
        RegisterClassA(&window);
        window.lpszClassName = frameClass;
        window.lpfnWndProc = frame_proc;
        window.lpszMenuName = MAKEINTRESOURCEA(ID_WORKSPACE_MENU);
        window.hIcon = LoadIconA(NULL, IDI_APPLICATION);
        RegisterClassA(&window);
        registered = TRUE;
    }

    HWND frame = CreateWindowExA(0, frameClass, "Docking and Menu Reference",
                                  WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                                  60, 44, 615, 412, owner, NULL, instance, NULL);
    if (frame)
        ShowWindow(frame, SW_SHOW);
}
