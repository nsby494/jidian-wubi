#ifndef FREEWB_MAC_IMK_BRIDGE_H
#define FREEWB_MAC_IMK_BRIDGE_H

#include <string>
#include <vector>

#include "idbus.h"

@class FreeWBIMKController;

namespace freewb::imk
{

/** IDBus 的 macOS 实现：进程内直连 IMK 控制器，无 D-Bus / XPC 往返。
 * 所有调用均发生在主线程（IMK 事件回调线程）。 */
class MacIMKBridge final : public ::freewb::ipc::IDBus
{
public:
    explicit MacIMKBridge(FreeWBIMKController *controller);
    ~MacIMKBridge() override;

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

private:
    __unsafe_unretained FreeWBIMKController *controller_;
};

} // namespace freewb::imk

#endif
