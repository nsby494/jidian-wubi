#import <Cocoa/Cocoa.h>
#import "PreferencesController.h"

int main(int argc, char *argv[])
{
    @autoreleasepool
    {
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        PreferencesController *delegate = [[PreferencesController alloc] init];
        [NSApp setDelegate:delegate];
        [NSApp run];
    }
    return 0;
}
