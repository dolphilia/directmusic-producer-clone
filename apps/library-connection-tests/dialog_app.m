#import <AppKit/AppKit.h>
#include "check.h"
#include <stdbool.h>

int check_dialog_transfer(const char *scratch, bool interactive, bool select_files);

int main(int argc, char **argv)
{
    @autoreleasepool {
        CHECK(argc == 1 || argc == 2);
        [NSApplication sharedApplication];
        return check_dialog_transfer(argc == 2 ? argv[1] : CONNECTION_TEST_SCRATCH, true, true);
    }
}
