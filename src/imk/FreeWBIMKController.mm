#import "FreeWBIMKController.h"
#import "CarbonKeyMap.h"
#import "MacIMKBridge.h"

#import <AppKit/AppKit.h>
#import <os/log.h>
#import <objc/message.h>

#include <cstdint>
#include <memory>

#include "config.h"
#include "chttrans.h"
#include "freewb.h"
#include "key.h"
#include "settings.h"

@interface FreeWBIMKController ()
{
@private
    std::unique_ptr<freewb::Freewb> _engine;
    std::unique_ptr<freewb::imk::MacIMKBridge> _bridge;
    IMKCandidates *_candidates;
    __unsafe_unretained id<IMKTextInput> _activeClient;
    NSString *_preeditText;
    NSUInteger _caret;
    NSArray<NSString *> *_candidateStrings;
    uint64_t _lastUiSignature;
    BOOL _toolbarVisible;
    NSString *_inputModeLabel;
}
- (void)syncUIWithClient:(id)sender;
- (void)commitText:(const std::string &)text;
- (void)setupUserDataDir;
@end

static uint64_t fnv1aAppend(uint64_t hash, const void *data, size_t len)
{
    const uint8_t *p = static_cast<const uint8_t *>(data);
    for (size_t i = 0; i < len; ++i)
    {
        hash ^= p[i];
        hash *= 1099511628211ULL;
    }
    return hash;
}

@implementation FreeWBIMKController

- (id)initWithServer:(IMKServer *)server delegate:(id)delegate client:(id)inputClient
{
    self = [super initWithServer:server delegate:delegate client:inputClient];
    if (self == nil) return nil;

    [self setupUserDataDir];
    _preeditText = @"";
    _caret = 0;
    _candidateStrings = @[];
    _lastUiSignature = 0;
    _toolbarVisible = NO;
    _activeClient = nil;

    _candidates = [[IMKCandidates alloc] initWithServer:server panelType:kIMKMain];
    // 候选选字与翻页交由核心引擎处理，避免 IMKCandidates 与引擎重复消费数字键。
    [_candidates setSelectionKeys:@[]];

    [[NSDistributedNotificationCenter defaultCenter] addObserver:self
                                                        selector:@selector(configChanged:)
                                                            name:@"org.openkylin.freewb.configChanged"
                                                          object:nil];

    _bridge = std::make_unique<freewb::imk::MacIMKBridge>(self);
    __weak typeof(self) weakSelf = self;
    _engine = std::make_unique<freewb::Freewb>(
        static_cast<freewb::ipc::IDBus *>(_bridge.get()),
        [weakSelf](const std::string &text) {
            [weakSelf commitText:text];
        });

    return self;
}

- (void)dealloc
{
    [[NSDistributedNotificationCenter defaultCenter] removeObserver:self];
    _engine.reset();
    _bridge.reset();
}

- (void)configChanged:(NSNotification *)note
{
    (void)note;
    _engine->reloadConfig();
    _lastUiSignature = 0;
}

#pragma mark - 数据目录

- (void)setupUserDataDir
{
    NSString *home = NSHomeDirectory();
    NSString *userDir = [home stringByAppendingPathComponent:@"Library/Application Support/FreeWB"];
    NSFileManager *fm = [NSFileManager defaultManager];
    NSString *dataDir = [userDir stringByAppendingPathComponent:@"data"];
    if (![fm fileExistsAtPath:dataDir])
    {
        NSString *src = [[[NSBundle mainBundle] resourcePath] stringByAppendingPathComponent:@"data"];
        if ([fm fileExistsAtPath:src])
        {
            NSError *err = nil;
            [fm createDirectoryAtPath:[userDir stringByDeletingLastPathComponent]
          withIntermediateDirectories:YES
                           attributes:nil
                                error:&err];
            [fm copyItemAtPath:src toPath:dataDir error:&err];
            if (err != nil) os_log(OS_LOG_DEFAULT, "FreeWB: copy data failed: %{public}@", err.localizedDescription);
        }
    }
}

#pragma mark - IMKServerInput

- (BOOL)handleEvent:(NSEvent *)event client:(id)sender
{
    _activeClient = sender;
    const uint32_t flags = static_cast<uint32_t>(event.modifierFlags);
    if (freewb::imk::shouldPassThrough(flags)) return NO;

    if (event.type != NSKeyDown) return NO;

    const auto sym = freewb::imk::carbonKeyCodeToFreewbSym(static_cast<uint16_t>(event.keyCode), flags);
    const auto state = freewb::imk::carbonModifiersToFreewbState(flags);
    const bool handled = _engine->processKeyPress(sym, state);

    // IMK 通常不投递 NSKeyUp；中英切换键需要"按下再抬起"，此处在按下且无修饰键时立即补发释放。
    const std::string &switchToken = settings::instance().get_cnEnSwitch();
    const auto switchSym = freewb::Key::keySymFromUniqueName(switchToken.c_str());
    if (!switchToken.empty() && switchToken != "KEY_NONE" && freewb::Key::isSameKeySymbol(sym, switchSym) &&
        freewb::Key::hasNoModifier(state))
    {
        _engine->processKeyRelease(sym, state);
    }

    _engine->updateCandidateAndPreeditToUI();
    [self syncUIWithClient:sender];
    return handled ? YES : NO;
}

- (NSArray *)candidates
{
    return _candidateStrings;
}

- (NSArray *)candidates:(id)sender
{
    (void)sender;
    return _candidateStrings;
}

- (void)candidateSelected:(NSAttributedString *)candidateString
{
    (void)candidateString;
    // 选字由核心引擎按键处理，这里不做额外上屏。
}

#pragma mark - IMKStateSetting

- (void)activateServer:(id)sender
{
    _activeClient = sender;
    _engine->activate();
    [self syncUIWithClient:sender];
}

- (void)deactivateServer:(id)sender
{
    _engine->deactivate();
    [_candidates hide];
    [sender setMarkedText:@""
           selectionRange:NSMakeRange(0, 0)
         replacementRange:NSMakeRange(NSNotFound, 0)];
    _preeditText = @"";
    _caret = 0;
    _candidateStrings = @[];
    _lastUiSignature = 0;
    _activeClient = nil;
}

- (void)inputControllerWillClose
{
    [_candidates hide];
    _engine.reset();
    _bridge.reset();
}

- (void)setValue:(id)value forTag:(long)tag client:(id)sender
{
    (void)value;
    (void)tag;
    (void)sender;
    // Info.plist 中简/繁输入模式切换：后续按 tag 映射到 engineManager/chttrans。
}

- (NSMenu *)menu
{
    NSMenu *menu = [[NSMenu alloc] initWithTitle:@"极点五笔"];
    NSMenuItem *cnEn = [[NSMenuItem alloc] initWithTitle:@"中英文切换" action:@selector(toggleCnEn:) keyEquivalent:@""];
    [cnEn setTarget:self];
    [menu addItem:cnEn];

    NSMenuItem *cht = [[NSMenuItem alloc] initWithTitle:@"简繁转换" action:@selector(toggleChttrans:) keyEquivalent:@""];
    [cht setTarget:self];
    [menu addItem:cht];

    [menu addItem:[NSMenuItem separatorItem]];
    NSMenuItem *settings = [[NSMenuItem alloc] initWithTitle:@"设置…" action:@selector(openSettings) keyEquivalent:@""];
    [settings setTarget:self];
    [menu addItem:settings];

    NSMenuItem *confDir = [[NSMenuItem alloc] initWithTitle:@"打开用户目录" action:@selector(openUserDataDir) keyEquivalent:@""];
    [confDir setTarget:self];
    [menu addItem:confDir];
    return menu;
}

- (void)toggleCnEn:(id)sender
{
    (void)sender;
    _engine->engineManager()->toggleEnglishEngine();
}

- (void)toggleChttrans:(id)sender
{
    (void)sender;
    _engine->chttrans()->changeAvailable();
}

#pragma mark - 供 MacIMKBridge 调用

- (void)updateToolbarProperties:(const std::vector<std::string> &)props
{
    for (const auto &prop : props)
    {
        if (prop.rfind("chttrans:", 0) == 0)
        {
            _inputModeLabel = (prop == "chttrans:active") ? @"繁" : @"简";
        }
    }
}

- (void)setToolbarVisible:(BOOL)visible { _toolbarVisible = visible; }
- (void)setPreeditText:(const std::string &)text
{
    _preeditText = [NSString stringWithUTF8String:text.c_str()];
}
- (void)setPreeditCaret:(int)caret { _caret = caret > 0 ? static_cast<NSUInteger>(caret) : 0; }
- (void)setAuxText:(const std::string &)text { (void)text; }
- (void)setInputModeLabel:(NSString *)label { _inputModeLabel = label; }

- (void)setCandidateTexts:(const std::vector<std::string> &)texts
{
    NSMutableArray *arr = [NSMutableArray arrayWithCapacity:texts.size()];
    for (const auto &t : texts)
    {
        [arr addObject:[NSString stringWithUTF8String:t.c_str()]];
    }
    _candidateStrings = arr;
}

- (void)openSettings
{
    NSString *prefApp = [[[NSBundle mainBundle] resourcePath] stringByAppendingPathComponent:@"FreeWBPreferences.app"];
    if ([[NSFileManager defaultManager] fileExistsAtPath:prefApp])
    {
        [[NSWorkspace sharedWorkspace] openURL:[NSURL fileURLWithPath:prefApp]];
    }
}

- (void)openUserDataDir
{
    NSString *dir = [NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support/FreeWB"];
    [[NSWorkspace sharedWorkspace] openURL:[NSURL fileURLWithPath:dir]];
}

#pragma mark - UI 同步（签名 diff，避免无变化重绘）

- (void)syncUIWithClient:(id)sender
{
    uint64_t sig = 14695981039346656037ULL;
    const char *preeditBytes = [_preeditText UTF8String];
    if (preeditBytes != nullptr)
        sig = fnv1aAppend(sig, preeditBytes, [_preeditText lengthOfBytesUsingEncoding:NSUTF8StringEncoding]);
    sig = fnv1aAppend(sig, &_caret, sizeof(_caret));
    for (NSString *s in _candidateStrings)
    {
        const char *bytes = [s UTF8String];
        if (bytes != nullptr) sig = fnv1aAppend(sig, bytes, [s lengthOfBytesUsingEncoding:NSUTF8StringEncoding]);
    }
    if (sig == _lastUiSignature) return;
    _lastUiSignature = sig;

    id<IMKTextInput> client = sender ?: _activeClient;
    if (client == nil) return;

    NSUInteger caret = MIN(_caret, [_preeditText length]);
    [client setMarkedText:_preeditText
           selectionRange:NSMakeRange(caret, 0)
         replacementRange:NSMakeRange(NSNotFound, 0)];
    [self updateComposition];

    if ([_candidateStrings count] > 0)
    {
        [_candidates setCandidateData:_candidateStrings];
        // IMKCandidates 的 show 同时存在 show 与 show: 两种形态，运行时选择可用者。
        SEL showHintSel = NSSelectorFromString(@"show:");
        if ([_candidates respondsToSelector:showHintSel])
        {
            ((void (*)(id, SEL, NSInteger))objc_msgSend)(_candidates, showHintSel, 1);
        }
        else
        {
            SEL showSel = NSSelectorFromString(@"show");
            if ([_candidates respondsToSelector:showSel])
            {
                ((void (*)(id, SEL))objc_msgSend)(_candidates, showSel);
            }
        }
    }
    else
    {
        [_candidates hide];
    }
}

- (void)commitText:(const std::string &)text
{
    id<IMKTextInput> client = _activeClient;
    if (client == nil) return;
    NSString *str = [NSString stringWithUTF8String:text.c_str()];
    if (str.length == 0) return;
    [client insertText:str replacementRange:NSMakeRange(NSNotFound, 0)];
    _preeditText = @"";
    _caret = 0;
    _candidateStrings = @[];
    _lastUiSignature = 0;
    [self syncUIWithClient:client];
}

@end
