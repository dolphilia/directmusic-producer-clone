#define WINVER 0x0410
#define _WIN32_WINDOWS 0x0410
#define _WIN32_IE 0x0500
#define WIN32_LEAN_AND_MEAN

#include <stddef.h>
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <commdlg.h>
#include "resource.h"
#include "workspace.h"

/* Clang may emit this for zero-initialised structs even in freestanding mode. */
void *memset(void *destination, int value, size_t size)
{
    volatile unsigned char *byte = destination;
    while (size--)
        *byte++ = (unsigned char)value;
    return destination;
}

static HINSTANCE instance;
static HWND mdiFrame;
static HWND mdiClient;
static char savedText[128] = "Sample value";
static BOOL savedOption;

static void status(HWND dialog, const char *message)
{
    SendDlgItemMessageA(dialog, ID_STATUS, SB_SETTEXTA, 0, (LPARAM)message);
}

static INT_PTR CALLBACK property_page(HWND page, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_INITDIALOG:
        if (((PROPSHEETPAGEA *)lParam)->pszTemplate == MAKEINTRESOURCEA(ID_INPUT_PAGE))
            SetDlgItemTextA(page, ID_PAGE_TEXT, savedText);
        else
            CheckDlgButton(page, ID_PAGE_OPTION, savedOption ? BST_CHECKED : BST_UNCHECKED);
        SetWindowLongA(page, DWL_USER, 1);
        return TRUE;
    case WM_COMMAND:
        if (GetWindowLongA(page, DWL_USER) &&
            ((LOWORD(wParam) == ID_PAGE_TEXT && HIWORD(wParam) == EN_CHANGE) ||
             (LOWORD(wParam) == ID_PAGE_OPTION && HIWORD(wParam) == BN_CLICKED)))
            PropSheet_Changed(GetParent(page), page);
        break;
    case WM_NOTIFY:
        if (((NMHDR *)lParam)->code == PSN_APPLY) {
            if (GetDlgItem(page, ID_PAGE_TEXT))
                GetDlgItemTextA(page, ID_PAGE_TEXT, savedText, sizeof(savedText));
            else
                savedOption = IsDlgButtonChecked(page, ID_PAGE_OPTION) == BST_CHECKED;
            SetWindowLongA(page, DWL_MSGRESULT, PSNRET_NOERROR);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static void open_properties(HWND owner)
{
    HPROPSHEETPAGE handles[2];
    const WORD templates[] = {ID_INPUT_PAGE, ID_OPTIONS_PAGE};
    const char *titles[] = {"Text", "Options"};
    for (int i = 0; i < 2; ++i) {
        PROPSHEETPAGEA page = {0};
        page.dwSize = PROPSHEETPAGEA_V1_SIZE;
        page.dwFlags = PSP_USETITLE;
        page.hInstance = instance;
        page.pszTemplate = MAKEINTRESOURCEA(templates[i]);
        page.pszTitle = titles[i];
        page.pfnDlgProc = property_page;
        handles[i] = CreatePropertySheetPageA(&page);
        if (!handles[i]) {
            if (i > 0)
                DestroyPropertySheetPage(handles[0]);
            status(owner, "The property sheet page could not open.");
            return;
        }
    }

    PROPSHEETHEADERA sheet = {0};
    sheet.dwSize = PROPSHEETHEADERA_V1_SIZE;
    sheet.dwFlags = PSH_PROPTITLE;
    sheet.hwndParent = owner;
    sheet.hInstance = instance;
    sheet.pszCaption = "Sample";
    sheet.nPages = 2;
    sheet.phpage = handles;
    if (PropertySheetA(&sheet) == -1)
        status(owner, "The property sheet could not open.");
}

static void open_file(HWND owner)
{
    char filename[MAX_PATH] = {0};
    OPENFILENAMEA dialog = {0};
    dialog.lStructSize = OPENFILENAME_SIZE_VERSION_400A;
    dialog.hwndOwner = owner;
    dialog.lpstrFilter = "All Files (*.*)\0*.*\0";
    dialog.lpstrFile = filename;
    dialog.nMaxFile = MAX_PATH;
    dialog.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameA(&dialog))
        status(owner, filename);
    else if (CommDlgExtendedError())
        status(owner, "The file dialog could not open.");
    else
        status(owner, "File selection cancelled.");
}

static void choose_colour(HWND owner)
{
    static COLORREF colours[16];
    static COLORREF lastColour = RGB(0, 128, 128);
    CHOOSECOLORA dialog = {0};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = owner;
    dialog.rgbResult = lastColour;
    dialog.lpCustColors = colours;
    dialog.Flags = CC_RGBINIT;
    if (ChooseColorA(&dialog)) {
        char message[64];
        lastColour = dialog.rgbResult;
        wsprintfA(message, "Colour  R %u  G %u  B %u", (unsigned)GetRValue(lastColour),
                  (unsigned)GetGValue(lastColour), (unsigned)GetBValue(lastColour));
        status(owner, message);
    } else if (CommDlgExtendedError()) {
        status(owner, "The colour dialog could not open.");
    } else {
        status(owner, "Colour selection cancelled.");
    }
}

static LRESULT CALLBACK child_proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_PAINT) {
        PAINTSTRUCT paint;
        RECT area;
        BeginPaint(window, &paint);
        GetClientRect(window, &area);
        DrawTextA(paint.hdc, "Sample document", -1, &area, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
        EndPaint(window, &paint);
        return 0;
    }
    return DefMDIChildProcA(window, message, wParam, lParam);
}

static void add_document(HWND client)
{
    static unsigned number;
    char title[32];
    wsprintfA(title, "Document %u", ++number);
    MDICREATESTRUCTA document = {0};
    document.szClass = "ReferenceDocument";
    document.szTitle = title;
    document.hOwner = instance;
    document.x = document.y = document.cx = document.cy = CW_USEDEFAULT;
    document.style = WS_VISIBLE | WS_CHILD | WS_CLIPSIBLINGS | WS_OVERLAPPEDWINDOW;
    SendMessageA(client, WM_MDICREATE, 0, (LPARAM)&document);
}

static LRESULT CALLBACK mdi_proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_CREATE: {
        CLIENTCREATESTRUCT info = {GetSubMenu(GetMenu(window), 0), ID_MDI_CHILD_FIRST};
        mdiClient = CreateWindowExA(WS_EX_CLIENTEDGE, "MDICLIENT", "",
                                    WS_CHILD | WS_VISIBLE | WS_HSCROLL | WS_VSCROLL |
                                    WS_CLIPCHILDREN | WS_CLIPSIBLINGS | MDIS_ALLCHILDSTYLES,
                                    0, 0, 0, 0, window, NULL, instance, &info);
        if (!mdiClient)
            return -1;
        return 0;
    }
    case WM_SIZE:
        MoveWindow(mdiClient, 0, 0, LOWORD(lParam), HIWORD(lParam), TRUE);
        return 0;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case ID_MDI_NEW: add_document(mdiClient); return 0;
        case ID_MDI_TILE: SendMessageA(mdiClient, WM_MDITILE, MDITILE_VERTICAL, 0); return 0;
        case ID_MDI_CASCADE: SendMessageA(mdiClient, WM_MDICASCADE, 0, 0); return 0;
        case ID_MDI_ARRANGE: SendMessageA(mdiClient, WM_MDIICONARRANGE, 0, 0); return 0;
        case ID_MDI_CLOSE: DestroyWindow(window); return 0;
        }
        break;
    case WM_NCDESTROY: {
        LRESULT result = DefFrameProcA(window, mdiClient, message, wParam, lParam);
        mdiClient = NULL;
        mdiFrame = NULL;
        return result;
    }
    }
    return DefFrameProcA(window, mdiClient, message, wParam, lParam);
}

static void open_mdi(HWND owner)
{
    if (mdiFrame) {
        ShowWindow(mdiFrame, SW_RESTORE);
        SetForegroundWindow(mdiFrame);
        return;
    }

    HMENU menu = CreateMenu();
    HMENU windows = CreatePopupMenu();
    AppendMenuA(windows, MF_STRING, ID_MDI_NEW, "&New Document");
    AppendMenuA(windows, MF_STRING, ID_MDI_TILE, "&Tile");
    AppendMenuA(windows, MF_STRING, ID_MDI_CASCADE, "&Cascade");
    AppendMenuA(windows, MF_STRING, ID_MDI_ARRANGE, "&Arrange Icons");
    AppendMenuA(windows, MF_SEPARATOR, 0, NULL);
    AppendMenuA(windows, MF_STRING, ID_MDI_CLOSE, "Close &Frame");
    AppendMenuA(menu, MF_POPUP, (UINT_PTR)windows, "&Window");

    mdiFrame = CreateWindowExA(0, "ReferenceMDI", "MDI Window Reference",
                               WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                               CW_USEDEFAULT, CW_USEDEFAULT, 520, 330,
                               owner, menu, instance, NULL);
    if (mdiFrame) {
        ShowWindow(mdiFrame, SW_SHOW);
        add_document(mdiClient);
        add_document(mdiClient);
    } else {
        DestroyMenu(menu);
    }
}

static HTREEITEM tree_item(HWND tree, HTREEITEM parent, const char *name)
{
    TVINSERTSTRUCTA item = {0};
    item.hParent = parent;
    item.hInsertAfter = TVI_LAST;
    item.item.mask = TVIF_TEXT;
    item.item.pszText = (char *)name;
    return (HTREEITEM)SendMessageA(tree, TVM_INSERTITEMA, 0, (LPARAM)&item);
}

static void fill_tree_and_list(HWND dialog)
{
    HWND tree = GetDlgItem(dialog, ID_TREE);
    HTREEITEM root = tree_item(tree, TVI_ROOT, "Samples");
    HTREEITEM folder = tree_item(tree, root, "Folder");
    tree_item(tree, folder, "Nested item");
    tree_item(tree, root, "Another item");
    TreeView_Expand(tree, root, TVE_EXPAND);
    TreeView_SelectItem(tree, folder);

    HWND list = GetDlgItem(dialog, ID_LIST);
    SendMessageA(list, LVM_SETEXTENDEDLISTVIEWSTYLE, LVS_EX_FULLROWSELECT, LVS_EX_FULLROWSELECT);
    LVCOLUMNA column = {0};
    column.mask = LVCF_TEXT | LVCF_WIDTH;
    column.pszText = "Name";
    column.cx = 125;
    SendMessageA(list, LVM_INSERTCOLUMNA, 0, (LPARAM)&column);
    column.pszText = "Type";
    column.cx = 89;
    SendMessageA(list, LVM_INSERTCOLUMNA, 1, (LPARAM)&column);

    const char *names[] = {"Alpha", "Beta", "Gamma", "Delta", "Epsilon", "Zeta", "Eta", "Theta"};
    for (int i = 0; i < (int)(sizeof(names) / sizeof(names[0])); ++i) {
        LVITEMA item = {0};
        item.mask = LVIF_TEXT;
        item.iItem = i;
        item.pszText = (char *)names[i];
        SendMessageA(list, LVM_INSERTITEMA, 0, (LPARAM)&item);
        item.iSubItem = 1;
        item.pszText = i % 2 ? "Group B" : "Group A";
        SendMessageA(list, LVM_SETITEMTEXTA, i, (LPARAM)&item);
    }
    ListView_SetItemState(list, 1, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
}

static void tree_context_menu(HWND dialog, HWND tree, LPARAM location)
{
    POINT point = {GET_X_LPARAM(location), GET_Y_LPARAM(location)};
    HTREEITEM item = TreeView_GetSelection(tree);
    if (location == (LPARAM)-1) {
        RECT row;
        if (!item || !TreeView_GetItemRect(tree, item, &row, TRUE))
            return;
        point.x = row.left;
        point.y = row.bottom;
        ClientToScreen(tree, &point);
    } else {
        TVHITTESTINFO hit = {0};
        hit.pt = point;
        ScreenToClient(tree, &hit.pt);
        item = TreeView_HitTest(tree, &hit);
        if (!item)
            return;
        TreeView_SelectItem(tree, item);
    }

    HMENU menu = CreatePopupMenu();
    if (!menu)
        return;
    UINT expandable = TreeView_GetChild(tree, item) ? MF_ENABLED : MF_GRAYED;
    AppendMenuA(menu, MF_STRING | expandable, ID_TREE_EXPAND, "&Expand");
    AppendMenuA(menu, MF_STRING | expandable, ID_TREE_COLLAPSE, "&Collapse");
    AppendMenuA(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuA(menu, MF_STRING, ID_PROPERTIES, "&Properties...");
    UINT command = (UINT)TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON,
                                       point.x, point.y, 0, dialog, NULL);
    DestroyMenu(menu);
    switch (command) {
    case ID_TREE_EXPAND: TreeView_Expand(tree, item, TVE_EXPAND); break;
    case ID_TREE_COLLAPSE: TreeView_Expand(tree, item, TVE_COLLAPSE); break;
    case ID_PROPERTIES: open_properties(dialog); break;
    }
}

static void fill_toolbar(HWND dialog)
{
    HWND bar = GetDlgItem(dialog, ID_TOOLBAR);
    SendMessageA(bar, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);
    LRESULT images = SendMessageA(bar, TB_LOADIMAGES, IDB_STD_SMALL_COLOR, (LPARAM)HINST_COMMCTRL);
    TBBUTTON buttons[] = {
        {STD_FILENEW, ID_TOOL_NORMAL, TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
        {STD_PROPERTIES, ID_PROPERTIES, TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
        {0, 0, 0, TBSTYLE_SEP, {0}, 0, 0},
        {STD_FIND, ID_TOOL_CHECK, TBSTATE_ENABLED | TBSTATE_CHECKED, TBSTYLE_CHECK, {0}, 0, 0},
        {STD_FILESAVE, ID_TOOL_DISABLED, 0, TBSTYLE_BUTTON, {0}, 0, 0}
    };
    if (images >= 0) {
        for (int i = 0; i < 5; ++i)
            if (buttons[i].fsStyle != TBSTYLE_SEP)
                buttons[i].iBitmap += (int)images;
    }
    SendMessageA(bar, TB_ADDBUTTONS, 5, (LPARAM)buttons);
    SendMessageA(bar, TB_AUTOSIZE, 0, 0);
}

typedef struct {
    DWORD size, major, minor, build, platform;
} ControlVersion;

static void show_environment(HWND dialog)
{
    typedef HRESULT (CALLBACK *VersionProc)(ControlVersion *);
    VersionProc versionProc = (VersionProc)GetProcAddress(GetModuleHandleA("COMCTL32.DLL"),
                                                          "DllGetVersion");
    ControlVersion controls = {sizeof(controls), 0, 0, 0, 0};
    OSVERSIONINFOA os = {0};
    os.dwOSVersionInfoSize = sizeof(os);
    GetVersionExA(&os);

    HDC screen = GetDC(dialog);
    unsigned dpi = GetDeviceCaps(screen, LOGPIXELSX);
    unsigned colourDepth = GetDeviceCaps(screen, BITSPIXEL) * GetDeviceCaps(screen, PLANES);
    ReleaseDC(dialog, screen);
    char environment[160];
    if (versionProc && SUCCEEDED(versionProc(&controls))) {
        wsprintfA(environment, "Windows %lu.%lu.%lu    ComCtl32 %lu.%lu.%lu    %u DPI    %u-bit colour",
                  os.dwMajorVersion, os.dwMinorVersion, os.dwBuildNumber & 0xffffUL,
                  controls.major, controls.minor, controls.build, dpi, colourDepth);
    } else {
        wsprintfA(environment, "Windows %lu.%lu.%lu    ComCtl32 version unavailable    %u DPI",
                  os.dwMajorVersion, os.dwMinorVersion, os.dwBuildNumber & 0xffffUL, dpi);
    }
    SetDlgItemTextA(dialog, ID_ENVIRONMENT, environment);
}

static void set_range_value(HWND dialog, int position)
{
    if (position < 0)
        position = 0;
    if (position > 100)
        position = 100;
    SetScrollPos(GetDlgItem(dialog, ID_SCROLLBAR), SB_CTL, position, TRUE);
    SendDlgItemMessageA(dialog, ID_TRACKBAR, TBM_SETPOS, TRUE, position);
    SendDlgItemMessageA(dialog, ID_PROGRESS, PBM_SETPOS, position, 0);
    char message[32];
    wsprintfA(message, "Range value  %d / 100", position);
    status(dialog, message);
}

static void initialise_gallery(HWND dialog)
{
    show_environment(dialog);
    fill_tree_and_list(dialog);
    fill_toolbar(dialog);

    SetDlgItemTextA(dialog, ID_TEXT, "Sample");
    SendDlgItemMessageA(dialog, ID_SPIN, UDM_SETBUDDY, (WPARAM)GetDlgItem(dialog, ID_SPIN_NUMBER), 0);
    SendDlgItemMessageA(dialog, ID_SPIN, UDM_SETRANGE, 0, MAKELPARAM(99, 1));
    SendDlgItemMessageA(dialog, ID_SPIN, UDM_SETPOS, 0, 4);
    const char *modes[] = {"First", "Second", "Third"};
    for (int i = 0; i < 3; ++i)
        SendDlgItemMessageA(dialog, ID_COMBO, CB_ADDSTRING, 0, (LPARAM)modes[i]);
    SendDlgItemMessageA(dialog, ID_COMBO, CB_SETCURSEL, 0, 0);
    CheckRadioButton(dialog, ID_VARIANT, ID_VARIANT + 1, ID_VARIANT);
    ShowScrollBar(GetDlgItem(dialog, ID_SCROLLBAR), SB_CTL, TRUE);
    SetScrollRange(GetDlgItem(dialog, ID_SCROLLBAR), SB_CTL, 0, 100, FALSE);
    SendDlgItemMessageA(dialog, ID_TRACKBAR, TBM_SETTICFREQ, 10, 0);
    set_range_value(dialog, 38);
}

static INT_PTR CALLBACK gallery_proc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_INITDIALOG:
        initialise_gallery(dialog);
        return TRUE;
    case WM_CLOSE:
        DestroyWindow(dialog);
        return TRUE;
    case WM_DESTROY:
        PostQuitMessage(0);
        return TRUE;
    case WM_CONTEXTMENU:
        if ((HWND)wParam == GetDlgItem(dialog, ID_TREE)) {
            tree_context_menu(dialog, (HWND)wParam, lParam);
            return TRUE;
        }
        break;
    case WM_HSCROLL: {
        HWND source = (HWND)lParam;
        if (source == GetDlgItem(dialog, ID_TRACKBAR)) {
            set_range_value(dialog, (int)SendMessageA(source, TBM_GETPOS, 0, 0));
            return TRUE;
        }
        if (source != GetDlgItem(dialog, ID_SCROLLBAR))
            break;
        int position = GetScrollPos(source, SB_CTL);
        switch (LOWORD(wParam)) {
        case SB_THUMBPOSITION:
        case SB_THUMBTRACK: position = HIWORD(wParam); break;
        case SB_LINELEFT: --position; break;
        case SB_LINERIGHT: ++position; break;
        case SB_PAGELEFT: position -= 10; break;
        case SB_PAGERIGHT: position += 10; break;
        case SB_LEFT: position = 0; break;
        case SB_RIGHT: position = 100; break;
        default: return TRUE;
        }
        set_range_value(dialog, position);
        return TRUE;
    }
    case WM_NOTIFY: {
        NMHDR *notice = (NMHDR *)lParam;
        if (notice->code != TTN_NEEDTEXTA)
            break;
        NMTTDISPINFOA *tip = (NMTTDISPINFOA *)lParam;
        switch (tip->hdr.idFrom) {
        case ID_TOOL_NORMAL: tip->lpszText = "Normal button"; return TRUE;
        case ID_TOOL_CHECK: tip->lpszText = "Check button"; return TRUE;
        case ID_PROPERTIES: tip->lpszText = "Properties"; return TRUE;
        }
        break;
    }
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDCANCEL: DestroyWindow(dialog); return TRUE;
        case ID_PROPERTIES: open_properties(dialog); return TRUE;
        case ID_OPEN: open_file(dialog); return TRUE;
        case ID_COLOUR: choose_colour(dialog); return TRUE;
        case ID_MDI: open_mdi(dialog); return TRUE;
        case ID_DOCK_WORKSPACE: open_dock_workspace(dialog, instance); return TRUE;
        case ID_TOOL_NORMAL: status(dialog, "Normal toolbar button pressed."); return TRUE;
        case ID_TOOL_CHECK:
            status(dialog, SendDlgItemMessageA(dialog, ID_TOOLBAR, TB_ISBUTTONCHECKED,
                                               ID_TOOL_CHECK, 0) ? "Toolbar button checked."
                                                                 : "Toolbar button unchecked.");
            return TRUE;
        case ID_DISABLE: {
            BOOL enabled = IsDlgButtonChecked(dialog, ID_DISABLE) == BST_UNCHECKED;
            const int fields[] = {ID_TEXT, ID_SPIN_NUMBER, ID_SPIN, ID_COMBO};
            for (int i = 0; i < 4; ++i)
                EnableWindow(GetDlgItem(dialog, fields[i]), enabled);
            return TRUE;
        }
        }
        break;
    }
    return FALSE;
}

void __cdecl start(void)
{
    instance = GetModuleHandleA(NULL);
    INITCOMMONCONTROLSEX controls = {sizeof(controls), ICC_WIN95_CLASSES | ICC_BAR_CLASSES};
    InitCommonControlsEx(&controls);

    WNDCLASSA window = {0};
    window.hInstance = instance;
    window.hCursor = LoadCursorA(NULL, IDC_ARROW);
    window.hIcon = LoadIconA(NULL, IDI_APPLICATION);
    window.hbrBackground = (HBRUSH)(COLOR_APPWORKSPACE + 1);
    window.lpfnWndProc = mdi_proc;
    window.lpszClassName = "ReferenceMDI";
    RegisterClassA(&window);
    window.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    window.lpfnWndProc = child_proc;
    window.lpszClassName = "ReferenceDocument";
    RegisterClassA(&window);

    HWND gallery = CreateDialogParamA(instance, MAKEINTRESOURCEA(ID_GALLERY), NULL, gallery_proc, 0);
    if (!gallery) {
        MessageBoxA(NULL, "The sample controls could not be created.", "Win32 Control Reference",
                    MB_OK | MB_ICONERROR);
        ExitProcess(1);
    }
    ShowWindow(gallery, SW_SHOW);
    MSG message;
    int result;
    while ((result = GetMessageA(&message, NULL, 0, 0)) > 0) {
        if (mdiClient && TranslateMDISysAccel(mdiClient, &message))
            continue;
        if (IsDialogMessageA(gallery, &message))
            continue;
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    ExitProcess(result < 0 ? 1 : 0);
}
