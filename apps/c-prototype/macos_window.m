#include "macos_window.h"

#import <AppKit/AppKit.h>
#import <QuartzCore/CAMetalLayer.h>
#import <QuartzCore/QuartzCore.h>
#include <stdlib.h>
#include <string.h>

#define GLFW_INCLUDE_NONE
#define GLFW_EXPOSE_NATIVE_COCOA
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

bool prototype_macos_present(GLFWwindow *window, const PrototypeRaster *raster)
{
    @autoreleasepool {
        NSWindow *native_window = glfwGetCocoaWindow(window);
        NSView *view = native_window.contentView;
        if (!view || !raster->pixels)
            return false;

        /* The compositor can retain the displayed image after the next raster frame. */
        CFDataRef data = CFDataCreate(kCFAllocatorDefault, raster->pixels,
                                     (CFIndex)(raster->row_bytes * (size_t)raster->height));
        if (!data)
            return false;
        CGDataProviderRef provider = CGDataProviderCreateWithCFData(data);
        CFRelease(data);
        if (!provider)
            return false;
        CGColorSpaceRef color_space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        CGImageRef image = color_space ? CGImageCreate(raster->width, raster->height, 8, 32,
            raster->row_bytes, color_space, kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big,
            provider, NULL, false, kCGRenderingIntentDefault) : NULL;
        CGDataProviderRelease(provider);
        if (color_space)
            CGColorSpaceRelease(color_space);
        if (!image)
            return false;

        view.wantsLayer = YES;
        [CATransaction begin];
        [CATransaction setDisableActions:YES];
        view.layer.contentsScale = native_window.backingScaleFactor;
        view.layer.contentsGravity = kCAGravityTopLeft;
        view.layer.contents = (__bridge id)image;
        [CATransaction commit];
        CGImageRelease(image);
        return true;
    }
}

void prototype_macos_sync_metal_layer(GLFWwindow *window, void *opaque)
{
    @autoreleasepool {
        CAMetalLayer *layer = (__bridge CAMetalLayer *)opaque;
        NSWindow *native = glfwGetCocoaWindow(window);
        [CATransaction begin];
        [CATransaction setDisableActions:YES];
        layer.frame = native.contentView.bounds;
        layer.contentsScale = native.backingScaleFactor;
        [CATransaction commit];
    }
}

void *prototype_macos_attach_metal_layer(GLFWwindow *window)
{
    @autoreleasepool {
        NSWindow *native = glfwGetCocoaWindow(window);
        NSView *view = native.contentView;
        CAMetalLayer *layer = [CAMetalLayer layer];
        if (!view || !layer)
            return NULL;
        view.wantsLayer = YES;
        [view.layer addSublayer:layer];
        prototype_macos_sync_metal_layer(window, (__bridge void *)layer);
        return (__bridge void *)layer;
    }
}

void prototype_macos_detach_metal_layer(void *opaque)
{
    @autoreleasepool {
        CAMetalLayer *layer = (__bridge CAMetalLayer *)opaque;
        [layer removeFromSuperlayer];
    }
}

static char *selected_path(GLFWwindow *window, NSSavePanel *panel)
{
    const bool accepted = [panel runModal] == NSModalResponseOK;
    [glfwGetCocoaWindow(window) makeKeyAndOrderFront:nil];
    const char *path = accepted ? panel.URL.fileSystemRepresentation : NULL;
    if (!path)
        return NULL;
    const size_t size = strlen(path) + 1;
    char *copy = malloc(size);
    if (copy)
        memcpy(copy, path, size);
    return copy;
}

char *prototype_macos_choose_project(GLFWwindow *window)
{
    @autoreleasepool {
        NSOpenPanel *panel = [NSOpenPanel openPanel];
        panel.canChooseFiles = YES;
        panel.canChooseDirectories = NO;
        panel.allowsMultipleSelection = NO;
        panel.title = @"Open Producer Project";
        return selected_path(window, panel);
    }
}

char *prototype_macos_choose_capture(GLFWwindow *window, bool wave)
{
    @autoreleasepool {
        NSSavePanel *panel = [NSSavePanel savePanel];
        panel.title = wave ? @"Capture WAV" : @"Capture MIDI";
        panel.nameFieldStringValue = wave ? @"Performance.wav" : @"Performance.mid";
        return selected_path(window, panel);
    }
}

void prototype_macos_choose_pchannel(GLFWwindow *window, uint32_t *channel)
{
    @autoreleasepool {
        NSAlert *dialog = [[NSAlert alloc] init];
        dialog.messageText = @"PChannel";
        [dialog addButtonWithTitle:@"Select"];
        [dialog addButtonWithTitle:@"Cancel"];
        NSTextField *input = [[NSTextField alloc] initWithFrame:NSMakeRect(0, 0, 180, 24)];
        input.stringValue = [NSString stringWithFormat:@"%u", *channel + 1];
        dialog.accessoryView = input;
        [dialog.window setInitialFirstResponder:input];
        [input selectText:nil];
        const bool accepted = [dialog runModal] == NSAlertFirstButtonReturn;
        [glfwGetCocoaWindow(window) makeKeyAndOrderFront:nil];
        if (!accepted)
            return;
        NSScanner *scanner = [NSScanner scannerWithString:input.stringValue];
        long long number;
        if ([scanner scanLongLong:&number] && scanner.isAtEnd && number > 0 && number <= 0xfffffffcu)
            *channel = (uint32_t)(number - 1);
    }
}

PrototypeCloseAction prototype_macos_confirm_close(GLFWwindow *window, const char *document_name)
{
    @autoreleasepool {
        NSAlert *alert = [[NSAlert alloc] init];
        alert.messageText = document_name
            ? [NSString stringWithFormat:@"Save changes to “%s”?", document_name]
            : @"Save changes to the Project?";
        [alert addButtonWithTitle:@"Save"];
        [alert addButtonWithTitle:@"Cancel"];
        [alert addButtonWithTitle:@"Discard"];
        const NSModalResponse response = [alert runModal];
        [glfwGetCocoaWindow(window) makeKeyAndOrderFront:nil];
        switch (response) {
        case NSAlertFirstButtonReturn: return prototype_close_save;
        case NSAlertThirdButtonReturn: return prototype_close_discard;
        default: return prototype_close_cancel;
        }
    }
}
