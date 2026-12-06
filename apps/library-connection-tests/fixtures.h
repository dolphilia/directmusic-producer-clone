#ifndef LIBRARY_CONNECTION_FIXTURES_H
#define LIBRARY_CONNECTION_FIXTURES_H

#import <Foundation/Foundation.h>

#include "check.h"
#include <string.h>

static inline NSURL *make_fixture_directory(const char *root, NSString *prefix)
{
    CHECK(root && root[0] == '/');
    NSString *parent = [NSFileManager.defaultManager stringWithFileSystemRepresentation:root length:strlen(root)];
    NSString *name = [prefix stringByAppendingString:NSUUID.UUID.UUIDString];
    NSURL *directory = [[NSURL fileURLWithPath:parent isDirectory:YES] URLByAppendingPathComponent:name isDirectory:YES];
    CHECK([NSFileManager.defaultManager createDirectoryAtURL:directory withIntermediateDirectories:NO
        attributes:nil error:NULL]);
    return directory;
}

#endif
