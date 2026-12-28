// FreeWB macOS InputMethodKit 入口
#import <Cocoa/Cocoa.h>
#import <InputMethodKit/InputMethodKit.h>

int main(int argc, char *argv[])
{
    @autoreleasepool
    {
        NSBundle *bundle = [NSBundle mainBundle];
        NSString *connectionName = [bundle objectForInfoDictionaryKey:@"InputMethodConnectionName"];
        NSString *bundleID = [bundle bundleIdentifier];
        IMKServer *server = [[IMKServer alloc] initWithName:connectionName bundleIdentifier:bundleID];
        if (server == nil)
        {
            NSLog(@"FreeWB: failed to initialize IMKServer (%@ / %@)", connectionName, bundleID);
            return 1;
        }
        [[NSApplication sharedApplication] run];
    }
    return 0;
}
