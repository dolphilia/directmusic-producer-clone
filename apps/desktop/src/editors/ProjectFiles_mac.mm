#import <AppKit/AppKit.h>

#include <juce_core/juce_core.h>
#include <stdexcept>

namespace desktop {
juce::int64 projectClipboardChangeCount() {
    @autoreleasepool { return [[NSPasteboard generalPasteboard] changeCount]; }
}

juce::Array<juce::File> clipboardProjectFiles() {
    @autoreleasepool {
        juce::Array<juce::File> files;
        NSArray* urls = [[NSPasteboard generalPasteboard] readObjectsForClasses:@[[NSURL class]]
            options:@{NSPasteboardURLReadingFileURLsOnlyKey: @YES}];
        for (NSURL* url in urls)
            if (const auto* path = url.fileSystemRepresentation) files.add(juce::File(path));
        return files;
    }
}

void trashProjectFiles(const juce::Array<juce::File>& files) {
    @autoreleasepool {
        NSFileManager* manager = [NSFileManager defaultManager];
        NSMutableArray<NSURL*>* sources = [NSMutableArray array];
        NSMutableArray<NSURL*>* trashed = [NSMutableArray array];
        for (const auto& file : files) {
            NSURL* source = [NSURL fileURLWithPath:[NSString stringWithUTF8String:file.getFullPathName().toRawUTF8()]];
            NSURL* result = nil;
            NSError* error = nil;
            if ([manager trashItemAtURL:source resultingItemURL:&result error:&error]) {
                [sources addObject:source];
                [trashed addObject:result];
                continue;
            }
            auto message = juce::String("Could not move ") + file.getFileName() + " to Trash: "
                + juce::String::fromUTF8(error.localizedDescription.UTF8String);
            for (NSUInteger i = sources.count; i > 0; --i)
                if (![manager moveItemAtURL:trashed[i - 1] toURL:sources[i - 1] error:nullptr])
                    message += "\nRestore from Trash: " + juce::String::fromUTF8(trashed[i - 1].path.UTF8String);
            throw std::runtime_error(message.toStdString());
        }
    }
}
}
