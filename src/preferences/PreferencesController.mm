#import "PreferencesController.h"

#include "SimpleIni.h"

#include <cstring>
#include <string>

static const char *kConfigRelPath = "Library/Application Support/FreeWB/config.ini";

namespace
{
struct BoolOption
{
    const char *section;
    const char *key;
    const char *title;
};

const BoolOption kBoolOptions[] = {
    {"Engine", "WbzxEngine", "启用五笔引擎"},
    {"Engine", "PyEngine", "启用拼音引擎"},
    {"Engine", "WbpyEngine", "启用五笔拼音混输"},
    {"Misc", "simpTradFlg", "默认使用繁体输出"},
    {"Punctuation", "chinesePunc", "中文标点"},
    {"Misc", "fullWidthFlg", "默认全角"},
    {"Advanced", "typeEffect", "打字音效"},
    {"Advanced", "autoPhrase", "自动造词"},
};

struct KeyOption
{
    const char *token;
    const char *title;
};

const KeyOption kCnEnKeys[] = {
    {"KEY_LEFT_SHIFT", "左 Shift"},
    {"KEY_RIGHT_SHIFT", "右 Shift"},
    {"KEY_LEFT_CTRL", "左 Control"},
    {"KEY_RIGHT_CTRL", "右 Control"},
    {"KEY_CAPS", "Caps Lock"},
    {"KEY_NONE", "禁用"},
};

NSString *configPath()
{
    return [NSHomeDirectory() stringByAppendingPathComponent:[NSString stringWithUTF8String:kConfigRelPath]];
}

bool ensureParentDir(NSString *file)
{
    NSString *dir = [file stringByDeletingLastPathComponent];
    return [[NSFileManager defaultManager] createDirectoryAtPath:dir
                                     withIntermediateDirectories:YES
                                                      attributes:nil
                                                           error:nil];
}
} // namespace

@implementation PreferencesController
{
    NSWindow *_window;
    NSMutableArray<NSButton *> *_boolButtons;
    NSTextField *_candidateCountField;
    NSPopUpButton *_cnEnKeyPopup;
}

- (void)applicationDidFinishLaunching:(NSNotification *)notification
{
    (void)notification;
    [self buildWindow];
    [NSApp activateIgnoringOtherApps:YES];
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)sender
{
    (void)sender;
    return YES;
}

- (void)buildWindow
{
    _window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 460, 420)
                                          styleMask:(NSWindowStyleMaskTitled | NSWindowStyleMaskClosable)
                                            backing:NSBackingStoreBuffered
                                              defer:NO];
    _window.title = @"极点五笔设置";
    [_window center];

    NSStackView *stack = [[NSStackView alloc] initWithFrame:NSMakeRect(20, 20, 420, 380)];
    stack.orientation = NSUserInterfaceLayoutOrientationVertical;
    stack.alignment = NSLayoutAttributeLeading;
    stack.spacing = 10;
    stack.edgeInsets = NSEdgeInsetsMake(8, 8, 8, 8);

    CSimpleIniA ini(true, false, false);
    ini.SetQuotes(true);
    ini.LoadFile(configPath().UTF8String);

    _boolButtons = [NSMutableArray array];
    for (std::size_t i = 0; i < sizeof(kBoolOptions) / sizeof(kBoolOptions[0]); ++i)
    {
        const BoolOption &opt = kBoolOptions[i];
        NSButton *btn = [NSButton checkboxWithTitle:[NSString stringWithUTF8String:opt.title]
                                             target:self
                                             action:@selector(toggleBool:)];
        btn.tag = static_cast<NSInteger>(i);
        btn.state = ini.GetBoolValue(opt.section, opt.key, false) ? NSControlStateValueOn : NSControlStateValueOff;
        [_boolButtons addObject:btn];
        [stack addArrangedSubview:btn];
    }

    NSStackView *countRow = [[NSStackView alloc] init];
    countRow.orientation = NSUserInterfaceLayoutOrientationHorizontal;
    countRow.spacing = 8;
    NSTextField *countLabel = [NSTextField labelWithString:@"每页候选数："];
    _candidateCountField = [NSTextField textFieldWithString:[NSString stringWithFormat:@"%ld", ini.GetLongValue("CandidateWinUi", "candiWordCount", 5)]];
    _candidateCountField.frame = NSMakeRect(0, 0, 60, 24);
    [_candidateCountField setTarget:self];
    [_candidateCountField setAction:@selector(candidateCountChanged:)];
    [countRow addArrangedSubview:countLabel];
    [countRow addArrangedSubview:_candidateCountField];
    [stack addArrangedSubview:countRow];

    NSStackView *keyRow = [[NSStackView alloc] init];
    keyRow.orientation = NSUserInterfaceLayoutOrientationHorizontal;
    keyRow.spacing = 8;
    NSTextField *keyLabel = [NSTextField labelWithString:@"中英文切换键："];
    _cnEnKeyPopup = [[NSPopUpButton alloc] initWithFrame:NSMakeRect(0, 0, 180, 26) pullsDown:NO];
    for (std::size_t i = 0; i < sizeof(kCnEnKeys) / sizeof(kCnEnKeys[0]); ++i)
    {
        [_cnEnKeyPopup addItemWithTitle:[NSString stringWithUTF8String:kCnEnKeys[i].title]];
    }
    const char *curKey = ini.GetValue("ShortcutKey", "cnEnSwitch", "KEY_LEFT_SHIFT");
    for (std::size_t i = 0; i < sizeof(kCnEnKeys) / sizeof(kCnEnKeys[0]); ++i)
    {
        if (curKey != nullptr && std::strcmp(curKey, kCnEnKeys[i].token) == 0)
        {
            [_cnEnKeyPopup selectItemAtIndex:static_cast<NSInteger>(i)];
            break;
        }
    }
    [_cnEnKeyPopup setTarget:self];
    [_cnEnKeyPopup setAction:@selector(cnEnKeyChanged:)];
    [keyRow addArrangedSubview:keyLabel];
    [keyRow addArrangedSubview:_cnEnKeyPopup];
    [stack addArrangedSubview:keyRow];

    NSButton *openDir = [NSButton buttonWithTitle:@"打开用户数据目录" target:self action:@selector(openUserDataDir:)];
    [stack addArrangedSubview:openDir];

    NSButton *save = [NSButton buttonWithTitle:@"保存" target:self action:@selector(saveAll:)];
    [stack addArrangedSubview:save];

    _window.contentView = stack;
    [_window makeKeyAndOrderFront:nil];
}

- (void)saveIni:(CSimpleIniA &)ini
{
    NSString *path = configPath();
    ensureParentDir(path);
    ini.SaveFile(path.UTF8String);
    [[NSDistributedNotificationCenter defaultCenter] postNotificationName:@"org.openkylin.freewb.configChanged"
                                                                 object:nil
                                                               userInfo:nil
                                                     deliverImmediately:YES];
}

- (void)saveAll:(id)sender
{
    (void)sender;
    CSimpleIniA ini(true, false, false);
    ini.SetQuotes(true);
    NSString *path = configPath();
    ensureParentDir(path);
    ini.LoadFile(path.UTF8String);
    for (std::size_t i = 0; i < _boolButtons.count; ++i)
    {
        const BoolOption &opt = kBoolOptions[i];
        ini.SetBoolValue(opt.section, opt.key, _boolButtons[i].state == NSControlStateValueOn, nullptr, true);
    }
    const NSInteger count = _candidateCountField.integerValue;
    if (count >= 1 && count <= 20)
    {
        ini.SetLongValue("CandidateWinUi", "candiWordCount", static_cast<long>(count), nullptr, false, true);
    }
    const NSInteger keyIndex = _cnEnKeyPopup.indexOfSelectedItem;
    if (keyIndex >= 0 && keyIndex < static_cast<NSInteger>(sizeof(kCnEnKeys) / sizeof(kCnEnKeys[0])))
    {
        ini.SetValue("ShortcutKey", "cnEnSwitch", kCnEnKeys[keyIndex].token, nullptr, true);
    }
    [self saveIni:ini];
    NSBeep();
}

- (void)toggleBool:(NSButton *)sender
{
    (void)sender; // 统一在“保存”时落盘，避免逐项写文件。
}

- (void)candidateCountChanged:(NSTextField *)sender
{
    (void)sender;
}

- (void)cnEnKeyChanged:(NSPopUpButton *)sender
{
    (void)sender;
}

- (void)openUserDataDir:(id)sender
{
    (void)sender;
    NSString *dir = [NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support/FreeWB"];
    [[NSWorkspace sharedWorkspace] openURL:[NSURL fileURLWithPath:dir]];
}

@end
