#include "null_ipc.h"

namespace freewb::ipc
{

bool NullDBusProxy::bindDBusSignalCallback(DBusSignalCallback callback)
{
    (void)callback;
    return false;
}

void NullDBusProxy::callPanelUpdateProperties(const ToolbarPropertys &props) { (void)props; }
void NullDBusProxy::callPanelShowToolbar() {}
void NullDBusProxy::callPanelHideToolbar() {}
void NullDBusProxy::callPanelUpdateSpotRect(const SpotRectPayload &payload) { (void)payload; }
void NullDBusProxy::callPanelUpdateCandidate(const CandidatePayload &payload) { (void)payload; }
void NullDBusProxy::callPanelUpdatePreeditText(const PreeditPayload &payload) { (void)payload; }
void NullDBusProxy::callPanelUpdatePreeditCaret(int caret) { (void)caret; }
void NullDBusProxy::callPanelUpdateAux(const CandidateAuxPayload &payload) { (void)payload; }

void NullDBusProxy::callPanelSwitchInputModeMethod(const std::string &inputMode) { (void)inputMode; }
void NullDBusProxy::callPanelSwitchCharSetMethod() {}
void NullDBusProxy::callPanelSwitchChttransMethod() {}
void NullDBusProxy::callPanelSwitchCharWidthMethod() {}
void NullDBusProxy::callPanelSwitchPunctuationModeMethod() {}
void NullDBusProxy::callPanelToggleCapsStateMethod() {}

void NullDBusProxy::callAddUsrParseMethod(int flg, const std::string &wordCode, const std::string &wordText)
{
    (void)flg; (void)wordCode; (void)wordText;
}
void NullDBusProxy::callDeleteUsrParseMethod(int flg, const std::string &wordCode, const std::string &wordText)
{
    (void)flg; (void)wordCode; (void)wordText;
}
void NullDBusProxy::callDictQueryMethod(const std::string &wordText) { (void)wordText; }
void NullDBusProxy::callSwitchRecodeProofMethod() {}
void NullDBusProxy::callSwitchUncommonParseStateMethod(const std::string &wordText, int flg)
{
    (void)wordText; (void)flg;
}
void NullDBusProxy::callOpenUiSettingMethod() {}
void NullDBusProxy::callShowVersionInfoMethod() {}
void NullDBusProxy::callOpenProfessionalSettingMethod() {}
void NullDBusProxy::callModQuickTableMethod() {}
void NullDBusProxy::callModUserTableMethod() {}
void NullDBusProxy::callModWubiTableMethod() {}
void NullDBusProxy::callModPinyinTableMethod() {}
void NullDBusProxy::callOpenConfDirMethod() {}
void NullDBusProxy::callSwitchVirtualKeyboardModeMethod(int flg) { (void)flg; }
void NullDBusProxy::callShowVkBoardMethod() {}
void NullDBusProxy::callHideVkBoardMethod() {}
void NullDBusProxy::callSwitchTableMethod() {}
void NullDBusProxy::callSwitchToolbarHideFlgMethod() {}
void NullDBusProxy::callSwitchMarkAutoPairsFlgMethod() {}
std::string NullDBusProxy::callGetClipboardMethod() { return {}; }

} // namespace freewb::ipc
