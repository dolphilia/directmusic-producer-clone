#include <ApplicationServices/ApplicationServices.h>
#include <libproc.h>
#include <limits.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>

#include "check.h"

static CFTypeRef copy_attribute(AXUIElementRef element, CFStringRef name)
{
    CFTypeRef value = NULL;
    return AXUIElementCopyAttributeValue(element, name, &value) == kAXErrorSuccess ? value : NULL;
}

static bool attribute_equals(AXUIElementRef element, CFStringRef name, CFTypeRef expected)
{
    CFTypeRef value = copy_attribute(element, name);
    const bool matches = value && CFEqual(value, expected);
    if (value) CFRelease(value);
    return matches;
}

static bool named(AXUIElementRef element, CFStringRef name)
{
    return attribute_equals(element, kAXTitleAttribute, name) ||
           attribute_equals(element, kAXDescriptionAttribute, name) ||
           attribute_equals(element, kAXValueAttribute, name);
}

static AXUIElementRef find_named(AXUIElementRef element, CFStringRef name, unsigned depth)
{
    if (named(element, name)) return (AXUIElementRef)CFRetain(element);
    if (!depth) return NULL;

    CFArrayRef children = copy_attribute(element, kAXChildrenAttribute);
    if (!children) return NULL;
    CHECK(CFGetTypeID(children) == CFArrayGetTypeID());
    AXUIElementRef result = NULL;
    for (CFIndex index = 0; index < CFArrayGetCount(children) && !result; ++index) {
        AXUIElementRef child = (AXUIElementRef)CFArrayGetValueAtIndex(children, index);
        result = find_named(child, name, depth - 1);
    }
    CFRelease(children);
    return result;
}

static AXUIElementRef wait_for_element(AXUIElementRef parent, CFStringRef name)
{
    for (unsigned attempt = 0; attempt < 50; ++attempt) {
        AXUIElementRef element = find_named(parent, name, 12);
        if (element) return element;
        usleep(50000);
    }
    CFShow(name);
    fprintf(stderr, "Timed out finding the AX element.\n");
    exit(EXIT_FAILURE);
}

static void wait_for_focus(AXUIElementRef app, AXUIElementRef expected)
{
    for (unsigned attempt = 0; attempt < 50; ++attempt) {
        if (attribute_equals(app, kAXFocusedUIElementAttribute, expected)) return;
        usleep(50000);
    }
    CHECK(attribute_equals(app, kAXFocusedUIElementAttribute, expected));
}

static bool has_action(AXUIElementRef element, CFStringRef name)
{
    CFArrayRef actions = NULL;
    CHECK(AXUIElementCopyActionNames(element, &actions) == kAXErrorSuccess && actions);
    const bool supported = CFArrayContainsValue(actions, CFRangeMake(0, CFArrayGetCount(actions)), name);
    CFRelease(actions);
    return supported;
}

static void set_disclosing(AXUIElementRef row, bool open)
{
    CFBooleanRef value = open ? kCFBooleanTrue : kCFBooleanFalse;
    CHECK(AXUIElementSetAttributeValue(row, kAXDisclosingAttribute, value) == kAXErrorSuccess);
    for (unsigned attempt = 0; attempt < 50; ++attempt) {
        if (attribute_equals(row, kAXDisclosingAttribute, value)) return;
        usleep(50000);
    }
    CHECK(attribute_equals(row, kAXDisclosingAttribute, value));
}

static void verify_rows(AXUIElementRef outline, AXUIElementRef row)
{
    CHECK(attribute_equals(row, kAXDisclosingAttribute, kCFBooleanTrue));
    AXUIElementRef child = wait_for_element(outline, CFSTR("Sequence"));
    set_disclosing(row, false);
    CHECK(!find_named(outline, CFSTR("Sequence"), 12));
    set_disclosing(row, true);
    AXUIElementRef restored = wait_for_element(outline, CFSTR("Sequence"));
    CHECK(CFEqual(child, restored));
    CFRelease(restored);
    CFRelease(child);
}

static AXUIElementRef open_row_menu(AXUIElementRef app, AXUIElementRef window, AXUIElementRef row)
{
    CHECK(AXUIElementPerformAction(row, kAXShowMenuAction) == kAXErrorSuccess);
    AXUIElementRef details = wait_for_element(window, CFSTR("Include details"));
    wait_for_focus(app, details);
    return details;
}

static void verify_menus(AXUIElementRef app, AXUIElementRef window, AXUIElementRef row)
{
    AXUIElementRef details = open_row_menu(app, window, row);
    AXUIElementRef disabled = wait_for_element(window, CFSTR("Delete unavailable"));
    CHECK(attribute_equals(disabled, kAXEnabledAttribute, kCFBooleanFalse));
    CHECK(!has_action(disabled, kAXPressAction));
    CFRelease(disabled);

    CHECK(attribute_equals(details, kAXMenuItemMarkCharAttribute, CFSTR("✓")));
    CHECK(AXUIElementPerformAction(details, kAXPressAction) == kAXErrorSuccess);
    wait_for_focus(app, row);
    CHECK(!find_named(window, CFSTR("Include details"), 12));
    // A client can retain an element after the menu closes and still try to press it.
    (void)AXUIElementPerformAction(details, kAXPressAction);
    CFRelease(details);
    for (unsigned attempt = 0; attempt < 10; ++attempt) {
        CHECK(attribute_equals(app, kAXFocusedUIElementAttribute, row));
        CHECK(!find_named(window, CFSTR("Include details"), 12));
        usleep(20000);
    }

    details = open_row_menu(app, window, row);
    CHECK(!attribute_equals(details, kAXMenuItemMarkCharAttribute, CFSTR("✓")));
    CFRelease(details);
    AXUIElementRef sort = wait_for_element(window, CFSTR("Sort options"));
    CHECK(AXUIElementPerformAction(sort, kAXShowMenuAction) == kAXErrorSuccess);
    AXUIElementRef order = wait_for_element(window, CFSTR("By name"));
    wait_for_focus(app, order);
    CHECK(AXUIElementPerformAction(order, kAXPressAction) == kAXErrorSuccess);
    wait_for_focus(app, row);
    CHECK(!find_named(window, CFSTR("By name"), 12));
    CHECK(!find_named(window, CFSTR("Include details"), 12));
    CFRelease(order);
    CFRelease(sort);
}

int main(int argc, char **argv)
{
    CHECK(argc == 3 || (argc == 4 && !strcmp(argv[3], "--accesskit")));
    CHECK(AXIsProcessTrusted());
    char *end = NULL;
    const long id = strtol(argv[1], &end, 10);
    CHECK(end && !*end && id > 1 && id <= INT_MAX);
    char executable[PATH_MAX], actual[PROC_PIDPATHINFO_MAXSIZE];
    CHECK(realpath(argv[2], executable));
    CHECK(proc_pidpath((pid_t)id, actual, sizeof(actual)) > 0 && !strcmp(actual, executable));

    AXUIElementRef app = AXUIElementCreateApplication((pid_t)id);
    AXUIElementRef window = wait_for_element(app, CFSTR("Floating Project Tree"));
    AXUIElementRef outline = wait_for_element(window, CFSTR("Project Tree"));
    AXUIElementRef row = wait_for_element(outline, CFSTR("Demo Project"));
    Boolean writable = false;
    const AXError disclosure = AXUIElementIsAttributeSettable(row, kAXDisclosingAttribute, &writable);
    if (argc == 4) {
        CHECK(disclosure != kAXErrorSuccess || !writable);
        CHECK(!has_action(row, kAXShowMenuAction));
        puts("AccessKit: native row menu and writable disclosure are unavailable");
    } else {
        CHECK(disclosure == kAXErrorSuccess && writable);
        CHECK(has_action(row, kAXShowMenuAction));
        verify_rows(outline, row);
        verify_menus(app, window, row);
        puts("Canvas: row identity, checked and disabled items, submenu, stale action and focus passed");
    }
    CFRelease(row);
    CFRelease(outline);
    CFRelease(window);
    CFRelease(app);
    return EXIT_SUCCESS;
}
