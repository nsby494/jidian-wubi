// Carbon 虚拟键码 -> FreewbKeySym/State 映射单测
#include <iostream>

#include "CarbonKeyMap.h"

using namespace freewb;
using namespace freewb::imk;

static int failures = 0;

#define EXPECT_EQ(actual, expected, label)                                                                                        \
    do                                                                                                                           \
    {                                                                                                                            \
        if ((actual) != (expected))                                                                                              \
        {                                                                                                                        \
            std::cerr << "FAIL: " << (label) << " actual=" << static_cast<unsigned long>(actual)                                   \
                      << " expected=" << static_cast<unsigned long>(expected) << "\n";                                             \
            ++failures;                                                                                                          \
        }                                                                                                                        \
    } while (0)

int main()
{
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x00, 0), FreewbKey_a, "keyCode 0x00 -> a");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x00, kNSEventModifierFlagShift), FreewbKey_A, "Shift+a -> A");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x00, kNSEventModifierFlagCapsLock), FreewbKey_A, "CapsLock+a -> A");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x00, kNSEventModifierFlagShift | kNSEventModifierFlagCapsLock), FreewbKey_a,
              "CapsLock+Shift+a -> a");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x0C, 0), FreewbKey_q, "keyCode 0x0C -> q");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x10, 0), FreewbKey_y, "keyCode 0x10 -> y");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x11, 0), FreewbKey_t, "keyCode 0x11 -> t");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x12, 0), FreewbKey_1, "keyCode 0x12 -> 1");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x12, kNSEventModifierFlagShift), FreewbKey_exclam, "Shift+1 -> !");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x1D, 0), FreewbKey_0, "keyCode 0x1D -> 0");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x1D, kNSEventModifierFlagShift), FreewbKey_parenright, "Shift+0 -> )");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x29, kNSEventModifierFlagShift), FreewbKey_colon, "Shift+; -> :");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x2C, 0), FreewbKey_slash, "keyCode 0x2C -> /");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x2C, kNSEventModifierFlagShift), FreewbKey_question, "Shift+/ -> ?");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x24, 0), FreewbKey_Return, "Return");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x30, 0), FreewbKey_Tab, "Tab");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x31, 0), FreewbKey_space, "Space");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x33, 0), FreewbKey_BackSpace, "BackSpace");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x35, 0), FreewbKey_Escape, "Escape");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x75, 0), FreewbKey_Delete, "ForwardDelete");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x7B, 0), FreewbKey_Left, "Left arrow");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x7E, 0), FreewbKey_Up, "Up arrow");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x7A, 0), FreewbKey_F1, "F1");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x6F, 0), FreewbKey_F12, "F12");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x52, 0), FreewbKey_KP_0, "KP_0");
    EXPECT_EQ(carbonKeyCodeToFreewbSym(0x0A, 0), FreewbKey_None, "unknown keyCode -> None");

    EXPECT_EQ(carbonModifiersToFreewbState(0), FreewbKeyState_None, "no modifiers");
    EXPECT_EQ(carbonModifiersToFreewbState(kNSEventModifierFlagShift), FreewbKeyState_Shift, "shift state");
    EXPECT_EQ(carbonModifiersToFreewbState(kNSEventModifierFlagControl | kNSEventModifierFlagOption),
              static_cast<FreewbKeyState>(FreewbKeyState_Ctrl | FreewbKeyState_Alt), "ctrl+alt state");
    EXPECT_EQ(shouldPassThrough(kNSEventModifierFlagCommand), true, "Command passes through");
    EXPECT_EQ(shouldPassThrough(kNSEventModifierFlagShift | kNSEventModifierFlagControl), false,
              "Shift+Ctrl does not pass through");

    std::cout << "carbon_key_map_test " << (failures == 0 ? "OK" : "FAILED") << " (failures=" << failures << ")\n";
    return failures == 0 ? 0 : 1;
}
