#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <initguid.h>
#include <uiautomation.h>
#include <wchar.h>

#include "check.h"

static PROCESS_INFORMATION demo;
static HWND panel;

static BOOL CALLBACK find_panel(HWND window, LPARAM context)
{
    DWORD pid = 0;
    wchar_t title[64];
    GetWindowThreadProcessId(window, &pid);
    if (pid != demo.dwProcessId || !GetWindowTextW(window, title, 64) ||
        wcscmp(title, L"Floating Project Tree") != 0) return TRUE;
    *(HWND *)context = window;
    return FALSE;
}

static void stop_demo(void)
{
    if (panel) {
        HWND owner = GetWindow(panel, GW_OWNER);
        if (owner) PostMessageW(owner, WM_CLOSE, 0, 0);
    }
    if (WaitForSingleObject(demo.hProcess, 3000) == WAIT_TIMEOUT) {
        TerminateProcess(demo.hProcess, EXIT_FAILURE);
        WaitForSingleObject(demo.hProcess, 1000);
    }
    CloseHandle(demo.hProcess);
}

static void start_demo(const char *path)
{
    const int length = MultiByteToWideChar(CP_ACP, 0, path, -1, NULL, 0);
    CHECK(length > 0);
    wchar_t *executable = malloc((size_t)length * sizeof(*executable));
    CHECK(executable && MultiByteToWideChar(CP_ACP, 0, path, -1, executable, length));
    STARTUPINFOW startup = {.cb = sizeof(startup)};
    CHECK(CreateProcessW(executable, NULL, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &demo));
    free(executable);
    CloseHandle(demo.hThread);
    CHECK(atexit(stop_demo) == 0);
    const ULONGLONG deadline = GetTickCount64() + 5000;
    do {
        EnumWindows(find_panel, (LPARAM)&panel);
        if (panel) break;
        CHECK(WaitForSingleObject(demo.hProcess, 25) == WAIT_TIMEOUT);
    } while (GetTickCount64() < deadline);
    CHECK(panel);
}

static IUIAutomationElement *find(IUIAutomation *automation, IUIAutomationElement *root, const wchar_t *name)
{
    VARIANT value;
    VariantInit(&value);
    V_VT(&value) = VT_BSTR;
    V_BSTR(&value) = SysAllocString(name);
    CHECK(V_BSTR(&value));
    IUIAutomationCondition *condition = NULL;
    CHECK(SUCCEEDED(IUIAutomation_CreatePropertyCondition(automation, UIA_NamePropertyId, value, &condition)));
    VariantClear(&value);
    IUIAutomationElement *item = NULL;
    CHECK(SUCCEEDED(IUIAutomationElement_FindFirst(root, TreeScope_Subtree, condition, &item)));
    IUIAutomationCondition_Release(condition);
    return item;
}

static IUIAutomationElement *wait_for_element(IUIAutomation *automation, IUIAutomationElement *parent,
                                             const wchar_t *name)
{
    const ULONGLONG deadline = GetTickCount64() + 4000;
    do {
        IUIAutomationElement *item = find(automation, parent, name);
        if (item) return item;
        Sleep(25);
    } while (GetTickCount64() < deadline);
    fwprintf(stderr, L"UI Automation could not find %ls\n", name);
    exit(EXIT_FAILURE);
}

static void wait_for_focus(IUIAutomation *automation, IUIAutomationElement *expected)
{
    const ULONGLONG deadline = GetTickCount64() + 4000;
    do {
        IUIAutomationElement *focused = NULL;
        if (SUCCEEDED(IUIAutomation_GetFocusedElement(automation, &focused)) && focused) {
            BOOL equal = FALSE;
            HRESULT result = IUIAutomation_CompareElements(automation, focused, expected, &equal);
            IUIAutomationElement_Release(focused);
            if (SUCCEEDED(result) && equal) return;
        }
        Sleep(25);
    } while (GetTickCount64() < deadline);
    BSTR title = NULL;
    if (SUCCEEDED(IUIAutomationElement_get_CurrentName(expected, &title)) && title) {
        fwprintf(stderr, L"UI Automation focus did not return to %ls\n", title);
        SysFreeString(title);
    }
    exit(EXIT_FAILURE);
}

static void invoke(IUIAutomationElement *element)
{
    IUIAutomationInvokePattern *pattern = NULL;
    CHECK(SUCCEEDED(IUIAutomationElement_GetCurrentPatternAs(element, UIA_InvokePatternId,
          &IID_IUIAutomationInvokePattern, (void **)&pattern)) && pattern);
    CHECK(SUCCEEDED(IUIAutomationInvokePattern_Invoke(pattern)));
    IUIAutomationInvokePattern_Release(pattern);
}

static IUIAutomationTogglePattern *toggle_pattern(IUIAutomationElement *element, enum ToggleState expected)
{
    IUIAutomationTogglePattern *pattern = NULL;
    CHECK(SUCCEEDED(IUIAutomationElement_GetCurrentPatternAs(element, UIA_TogglePatternId,
          &IID_IUIAutomationTogglePattern, (void **)&pattern)) && pattern);
    enum ToggleState state;
    CHECK(SUCCEEDED(IUIAutomationTogglePattern_get_CurrentToggleState(pattern, &state)) && state == expected);
    return pattern;
}

static void verify_menu(IUIAutomation *automation, IUIAutomationElement *root, IUIAutomationElement *row)
{
    IUIAutomationElement *open = wait_for_element(automation, root, L"Open Row Menu");
    invoke(open);
    IUIAutomationElement *menu = wait_for_element(automation, root, L"Row actions");
    IUIAutomationElement *disabled = wait_for_element(automation, menu, L"Delete unavailable");
    BOOL enabled = TRUE;
    CHECK(SUCCEEDED(IUIAutomationElement_get_CurrentIsEnabled(disabled, &enabled)) && !enabled);
    IUIAutomationElement_Release(disabled);
    IUIAutomationElement *details = wait_for_element(automation, menu, L"Include details");
    wait_for_focus(automation, details);
    IUIAutomationTogglePattern *checked = toggle_pattern(details, ToggleState_On);
    CHECK(SUCCEEDED(IUIAutomationTogglePattern_Toggle(checked)));
    wait_for_focus(automation, row);
    CHECK(!find(automation, root, L"Row actions"));
    // The provider may still be held by the client after the menu closes.
    (void)IUIAutomationTogglePattern_Toggle(checked);
    IUIAutomationTogglePattern_Release(checked);
    IUIAutomationElement_Release(details);
    IUIAutomationElement_Release(menu);

    invoke(open);
    menu = wait_for_element(automation, root, L"Row actions");
    details = wait_for_element(automation, menu, L"Include details");
    IUIAutomationTogglePattern *unchecked = toggle_pattern(details, ToggleState_Off);
    IUIAutomationTogglePattern_Release(unchecked);
    IUIAutomationElement_Release(details);
    IUIAutomationElement *sort = wait_for_element(automation, menu, L"Sort options");
    IUIAutomationExpandCollapsePattern *submenu = NULL;
    CHECK(SUCCEEDED(IUIAutomationElement_GetCurrentPatternAs(sort, UIA_ExpandCollapsePatternId,
          &IID_IUIAutomationExpandCollapsePattern, (void **)&submenu)) && submenu);
    enum ExpandCollapseState expanded;
    CHECK(SUCCEEDED(IUIAutomationExpandCollapsePattern_get_CurrentExpandCollapseState(submenu, &expanded)) &&
          expanded == ExpandCollapseState_Collapsed);
    CHECK(SUCCEEDED(IUIAutomationExpandCollapsePattern_Expand(submenu)));
    IUIAutomationElement *child = wait_for_element(automation, sort, L"Sort");
    IUIAutomationElement *by_name = wait_for_element(automation, child, L"By name");
    wait_for_focus(automation, by_name);
    CHECK(SUCCEEDED(IUIAutomationExpandCollapsePattern_get_CurrentExpandCollapseState(submenu, &expanded)) &&
          expanded == ExpandCollapseState_Expanded);
    CHECK(SUCCEEDED(IUIAutomationExpandCollapsePattern_Collapse(submenu)));
    wait_for_focus(automation, sort);
    CHECK(!find(automation, menu, L"By name"));
    CHECK(SUCCEEDED(IUIAutomationExpandCollapsePattern_get_CurrentExpandCollapseState(submenu, &expanded)) &&
          expanded == ExpandCollapseState_Collapsed);
    IUIAutomationElement_Release(by_name);
    IUIAutomationElement_Release(child);

    CHECK(SUCCEEDED(IUIAutomationExpandCollapsePattern_Expand(submenu)));
    child = wait_for_element(automation, sort, L"Sort");
    by_name = wait_for_element(automation, child, L"By name");
    wait_for_focus(automation, by_name);
    CHECK(PostMessageW(panel, WM_KEYDOWN, VK_ESCAPE, 0));
    wait_for_focus(automation, sort);
    CHECK(!find(automation, menu, L"By name"));
    CHECK(PostMessageW(panel, WM_KEYDOWN, VK_ESCAPE, 0));
    wait_for_focus(automation, row);
    CHECK(!find(automation, root, L"Row actions"));
    IUIAutomationElement_Release(by_name);
    IUIAutomationElement_Release(child);
    IUIAutomationExpandCollapsePattern_Release(submenu);
    IUIAutomationElement_Release(sort);
    IUIAutomationElement_Release(menu);
    IUIAutomationElement_Release(open);
}

int main(int argc, char **argv)
{
    CHECK(argc == 2 && SUCCEEDED(CoInitializeEx(NULL, COINIT_MULTITHREADED)));
    start_demo(argv[1]);
    IUIAutomation *automation = NULL;
    CHECK(SUCCEEDED(CoCreateInstance(&CLSID_CUIAutomation, NULL, CLSCTX_INPROC_SERVER,
          &IID_IUIAutomation, (void **)&automation)) && automation);
    IUIAutomationElement *root = NULL;
    CHECK(SUCCEEDED(IUIAutomation_ElementFromHandle(automation, panel, &root)) && root);
    IUIAutomationElement *row = wait_for_element(automation, root, L"Demo Project");
    verify_menu(automation, root, row);
    IUIAutomationElement_Release(row);
    IUIAutomationElement_Release(root);
    IUIAutomation_Release(automation);
    CoUninitialize();
    HWND owner = GetWindow(panel, GW_OWNER);
    CHECK(owner && PostMessageW(owner, WM_CLOSE, 0, 0));
    CHECK(WaitForSingleObject(demo.hProcess, 3000) == WAIT_OBJECT_0);
    DWORD exit_code;
    CHECK(GetExitCodeProcess(demo.hProcess, &exit_code) && exit_code == EXIT_SUCCESS);
    panel = NULL;
    puts("External UI Automation: menu hierarchy, disabled and checked items, stale action, and both Escape focus transitions passed");
    return EXIT_SUCCESS;
}
