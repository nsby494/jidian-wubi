#import "MacIMKBridge.h"
#import "FreeWBIMKController.h"

#import <AppKit/AppKit.h>

#include "config.h"

namespace freewb::imk
{

MacIMKBridge::MacIMKBridge(FreeWBIMKController *controller) : controller_(controller) {}
MacIMKBridge::~MacIMKBridge() = default;

bool MacIMKBridge::bindDBusSignalCallback(DBusSignalCallback callback)
{
    (void)callback;
    // macOS 无 D-Bus；UI → 引擎事件由控制器直接调用 Freewb 方法。
    return false;
}

void MacIMKBridge::callPanelUpdateProperties(const ToolbarPropertys &props)
{
    [controller_ updateToolbarProperties:props];
}

void MacIMKBridge::callPanelShowToolbar() { [controller_ setToolbarVisible:YES]; }
void MacIMKBridge::callPanelHideToolbar() { [controller_ setToolbarVisible:NO]; }
void MacIMKBridge::callPanelUpdateSpotRect(const SpotRectPayload &payload) { (void)payload; /* IMKCandidates 自动跟随插入点 */ }

void MacIMKBridge::callPanelUpdateCandidate(const CandidatePayload &payload)
{
    [controller_ setCandidateTexts:payload.texts];
}

void MacIMKBridge::callPanelUpdatePreeditText(const PreeditPayload &payload)
{
    [controller_ setPreeditText:payload.text];
}

void MacIMKBridge::callPanelUpdatePreeditCaret(int caret)
{
    [controller_ setPreeditCaret:caret];
}

void MacIMKBridge::callPanelUpdateAux(const CandidateAuxPayload &payload)
{
    [controller_ setAuxText:payload.text];
}

void MacIMKBridge::callPanelSwitchInputModeMethod(const std::string &inputMode)
{
    [controller_ setInputModeLabel:[NSString stringWithUTF8String:inputMode.c_str()]];
}
void MacIMKBridge::callPanelSwitchCharSetMethod() {}
void MacIMKBridge::callPanelSwitchChttransMethod() {}
void MacIMKBridge::callPanelSwitchCharWidthMethod() {}
void MacIMKBridge::callPanelSwitchPunctuationModeMethod() {}
void MacIMKBridge::callPanelToggleCapsStateMethod() {}

void MacIMKBridge::callAddUsrParseMethod(int flg, const std::string &wordCode, const std::string &wordText)
{
    (void)flg; (void)wordCode; (void)wordText;
}
void MacIMKBridge::callDeleteUsrParseMethod(int flg, const std::string &wordCode, const std::string &wordText)
{
    (void)flg; (void)wordCode; (void)wordText;
}
void MacIMKBridge::callDictQueryMethod(const std::string &wordText) { (void)wordText; }
void MacIMKBridge::callSwitchRecodeProofMethod() {}
void MacIMKBridge::callSwitchUncommonParseStateMethod(const std::string &wordText, int flg)
{
    (void)wordText; (void)flg;
}
void MacIMKBridge::callOpenUiSettingMethod() { [controller_ openSettings]; }
void MacIMKBridge::callShowVersionInfoMethod() {}
void MacIMKBridge::callOpenProfessionalSettingMethod() { [controller_ openSettings]; }
void MacIMKBridge::callModQuickTableMethod() {}
void MacIMKBridge::callModUserTableMethod() {}
void MacIMKBridge::callModWubiTableMethod() {}
void MacIMKBridge::callModPinyinTableMethod() {}
void MacIMKBridge::callOpenConfDirMethod() { [controller_ openUserDataDir]; }
void MacIMKBridge::callSwitchVirtualKeyboardModeMethod(int flg) { (void)flg; }
void MacIMKBridge::callShowVkBoardMethod() {}
void MacIMKBridge::callHideVkBoardMethod() {}
void MacIMKBridge::callSwitchTableMethod() {}
void MacIMKBridge::callSwitchToolbarHideFlgMethod() {}
void MacIMKBridge::callSwitchMarkAutoPairsFlgMethod() {}

std::string MacIMKBridge::callGetClipboardMethod()
{
    NSString *text = [[NSPasteboard generalPasteboard] stringForType:NSPasteboardTypeString];
    return text ? std::string([text UTF8String]) : std::string();
}

} // namespace freewb::imk
