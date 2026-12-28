#ifndef FREEWB_NULL_IPC_H
#define FREEWB_NULL_IPC_H

#include "idbus.h"

namespace freewb::ipc
{

/** 无 D-Bus 环境下的 IDBus 空实现；用于 macOS 独立编译与单元测试。
 * 生产环境由 src/imk/MacIMKBridge 提供完整实现。 */
class NullDBusProxy final : public IDBus
{
public:
    bool bindDBusSignalCallback(DBusSignalCallback callback) override;

    void callPanelUpdateProperties(const ToolbarPropertys &props) override;
    void callPanelShowToolbar() override;
    void callPanelHideToolbar() override;
    void callPanelUpdateSpotRect(const SpotRectPayload &payload) override;
    void callPanelUpdateCandidate(const CandidatePayload &payload) override;
    void callPanelUpdatePreeditText(const PreeditPayload &payload) override;
    void callPanelUpdatePreeditCaret(int caret) override;
    void callPanelUpdateAux(const CandidateAuxPayload &payload) override;

    void callPanelSwitchInputModeMethod(const std::string &inputMode) override;
    void callPanelSwitchCharSetMethod() override;
    void callPanelSwitchChttransMethod() override;
    void callPanelSwitchCharWidthMethod() override;
    void callPanelSwitchPunctuationModeMethod() override;
    void callPanelToggleCapsStateMethod() override;

    void callAddUsrParseMethod(int flg, const std::string &wordCode, const std::string &wordText) override;
    void callDeleteUsrParseMethod(int flg, const std::string &wordCode, const std::string &wordText) override;
    void callDictQueryMethod(const std::string &wordText) override;
    void callSwitchRecodeProofMethod() override;
    void callSwitchUncommonParseStateMethod(const std::string &wordText, int flg) override;
    void callOpenUiSettingMethod() override;
    void callShowVersionInfoMethod() override;
    void callOpenProfessionalSettingMethod() override;
    void callModQuickTableMethod() override;
    void callModUserTableMethod() override;
    void callModWubiTableMethod() override;
    void callModPinyinTableMethod() override;
    void callOpenConfDirMethod() override;
    void callSwitchVirtualKeyboardModeMethod(int flg) override;
    void callShowVkBoardMethod() override;
    void callHideVkBoardMethod() override;
    void callSwitchTableMethod() override;
    void callSwitchToolbarHideFlgMethod() override;
    void callSwitchMarkAutoPairsFlgMethod() override;
    std::string callGetClipboardMethod() override;
};

} // namespace freewb::ipc

#endif
