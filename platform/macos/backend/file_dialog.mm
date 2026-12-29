#include "../../../include/file_dialog.h"

#import <AppKit/AppKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

std::string openFileDialog(
    const std::string &title,
    const std::string &initialDirectory,
    const std::string &fileDescription,
    const std::string &extension)
{
    (void)fileDescription;

    @autoreleasepool {
        NSWindow *mainWindow = [NSApp keyWindow];

        NSOpenPanel *panel = [NSOpenPanel openPanel];
        panel.message = @(title.c_str());
        panel.canChooseFiles = YES;
        panel.canChooseDirectories = NO;
        panel.allowsMultipleSelection = NO;
        panel.directoryURL =
            [NSURL fileURLWithPath:@(initialDirectory.c_str()) isDirectory:YES].absoluteURL;

        UTType *type = [UTType typeWithFilenameExtension:@(extension.c_str())];
        if (type != nil) panel.allowedContentTypes = @[type];

        const NSModalResponse response = [panel runModal];
        [mainWindow makeKeyAndOrderFront:nil];

        return (response == NSModalResponseOK && panel.URL != nil)
            ? panel.URL.fileSystemRepresentation
            : "";
    }
}
